#pragma once

#include <switch.h>
#include "../include/desknx/FontFileValidation.hpp"
#include "../include/desknx/FontLoadPolicy.hpp"
#include "../include/desknx/FontRasterRetryPolicy.hpp"
#include "../include/desknx/FontGlyphPolicy.hpp"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cstddef>
#include <climits>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <deque>
#include <unordered_set>
#include <cstdint>

class FontRenderer {
public:
    using StorageGenerationValidator = bool (*)(std::uint64_t);

    struct FontLoadRequestSnapshot {
        std::string path;
        std::uint32_t revision{0};
        std::uint64_t storageGeneration{0};
        StorageGenerationValidator storageValidator{nullptr};
    };

    struct FrameStats {
        std::uint32_t drawCalls{0};
        std::uint32_t customFontFallbackDraws{0};
        std::uint32_t cacheHits{0};
        std::uint32_t fallbackHits{0};
        std::uint32_t cacheMisses{0};
        std::uint32_t staleJobsDiscarded{0};
        std::uint32_t obsoleteTexturesPruned{0};
        std::uint32_t texturesCreated{0};
        std::uint32_t deferredByBudget{0};
        std::uint32_t rasterFailures{0};
        std::uint32_t uploadFailures{0};
        std::uint32_t copyFailures{0};
        std::uint32_t retryDeferred{0};
        std::uint32_t missingGlyphFallbacks{0};
        double textPreparationMs{0.0};
        double rasterizationMs{0.0};
        double textureUploadMs{0.0};
        double maximumRasterizationMs{0.0};
        double maximumTextureUploadMs{0.0};
        double fontOpenMs{0.0};
        double maximumFontOpenMs{0.0};
        std::uint32_t fontOpenOperations{0};
        std::uint32_t queuedRequests{0};
        std::uint32_t cacheEvictions{0};
        double textureDestroyMs{0.0};
        std::size_t pendingRasterJobs{0};
    };

    FrameStats lastFrameStats() const noexcept { return lastFrameStats_; }
    double lastCacheClearMs() const noexcept { return lastCacheClearMs_; }
    std::uint32_t lastCacheClearTextures() const noexcept {
        return lastCacheClearTextures_;
    }

    bool initialize() {
        performanceFrequency_ = SDL_GetPerformanceFrequency();

        // initialize() may be called after a partial startup recovery or by a
        // host that re-enters the font subsystem. TTF_Init/plInitialize are
        // reference-counted/global services: never acquire them twice while
        // this instance already owns a live session.
        if (!ttfReady_) {
            if (TTF_Init() != 0) return false;
            ttfReady_ = true;
        }

        // Mutex allocation can fail independently of TTF. In that case the
        // system/bitmap fallback still works; custom asynchronous font loads
        // remain disabled until a later initialize() successfully creates it.
        if (!fontLoadMutex_)
            fontLoadMutex_ = SDL_CreateMutex();

        // The system shared font is the fallback, not a hard dependency:
        // user-installed TTF/OTF fonts work even when pl is unavailable.
        if (!plReady_ && R_SUCCEEDED(plInitialize(PlServiceType_User))) {
            plReady_ = true;
            (void)plGetSharedFontByType(&sharedFont_, PlSharedFontType_Standard);
        }
        return true;
    }

    void setRenderer(SDL_Renderer* renderer) {
        if (renderer_ != renderer) {
            invalidateRendererResources();
            renderer_ = renderer;
        }
    }

    // SDL_RENDER_DEVICE_RESET also invalidates texture contents when the
    // renderer pointer stays unchanged. Invoke this on the render thread.
    // Validated font bytes and TTF_Font faces are independent of SDL textures.
    void invalidateRendererResources() {
        clearCache();
        rasterQueue_.clear();
        pendingRasterFrames_.clear();
        rasterFailures_.clear();
        if (++rendererGeneration_ == 0) rendererGeneration_ = 1;
        previousFrameCustomMissCount_ = 0;
        frameCustomMissCount_ = 0;
        previousFrameUncachedTextCount_ = 0;
        frameUncachedTextCount_ = 0;
        customFaceConsistentThisFrame_ = false;
        bitmapFallbackConsistentThisFrame_ = false;
    }

    std::uint64_t rendererGeneration() const noexcept {
        return rendererGeneration_;
    }

    bool setCustomFont(const std::string& path,
                       std::uint64_t storageGeneration=0,
                       StorageGenerationValidator storageValidator=nullptr) {
        if (path == customFontPath_) return true;
        if (!ttfReady_) return false;

        if (path.empty()) {
            if (fontLoadThread_) return false;
            SDL_AtomicSet(&fontLoadCancel_,1);
            const auto nextRevision=desknx::font_load::NextRevision(
                static_cast<std::uint32_t>(SDL_AtomicGet(&fontLoadRevision_)));
            SDL_AtomicSet(&fontLoadRevision_,static_cast<int>(nextRevision));
            fontLoadExpectedRevision_=0;
            fontLoadStorageGeneration_=0;
            fontLoadStorageGenerationValidator_=nullptr;
            closeCustomFonts();
            customFontData_.clear();
            customFontPath_.clear();
            customWarmupRequestedMask_ = 0;
            customFontsOpenedMask_ = 0;
            customFontsFailedMask_ = 0;
            previousFrameCustomMissCount_ = 0;
            frameCustomMissCount_ = 0;
            previousFrameUncachedTextCount_ = 0;
            frameUncachedTextCount_ = 0;
            customFaceConsistentThisFrame_ = false;
            bitmapFallbackConsistentThisFrame_ = false;
            ++fontGeneration_;
            if (fontGeneration_ == 0) fontGeneration_ = 1;
            fittedTextCache_.clear();
            return true;
        }

        // SD reads run outside the UI thread. Only one file transaction may be
        // pending; the active face is kept until a validated replacement opens.
        if (path.size() > 512 || !fontLoadMutex_ || fontLoadThread_ ||
            !storageValidator || !storageValidator(storageGeneration)) return false;
        if (SDL_LockMutex(fontLoadMutex_) != 0) return false;
        fontLoadRequestedPath_ = path;
        fontLoadResultPath_.clear();
        fontLoadData_.clear();
        fontLoadSuccess_ = false;
        SDL_UnlockMutex(fontLoadMutex_);
        fontLoadFailed_ = false;
        fontLoadExpectedRevision_=desknx::font_load::NextRevision(
            static_cast<std::uint32_t>(SDL_AtomicGet(&fontLoadRevision_)));
        SDL_AtomicSet(&fontLoadRevision_,static_cast<int>(fontLoadExpectedRevision_));
        fontLoadStorageGeneration_=storageGeneration;
        fontLoadStorageGenerationValidator_=storageValidator;
        SDL_AtomicSet(&fontLoadCancel_,0);
        SDL_AtomicSet(&fontLoadDone_,0);
        fontLoadThread_ = SDL_CreateThread(fontLoadWorker, "DeskNX font file reader", this);
        if (!fontLoadThread_) {
            SDL_AtomicSet(&fontLoadCancel_,1);
            fontLoadExpectedRevision_=0;
            fontLoadStorageGeneration_=0;
            fontLoadStorageGenerationValidator_=nullptr;
            if (SDL_LockMutex(fontLoadMutex_) == 0) {
                fontLoadRequestedPath_.clear();
                SDL_UnlockMutex(fontLoadMutex_);
            }
            return false;
        }
        return true;
    }

    const std::string& customFontPath() const { return customFontPath_; }
    bool isLoadingCustomFont() const {
        const std::uint8_t pending = static_cast<std::uint8_t>(
            customWarmupRequestedMask_ &
            static_cast<std::uint8_t>(~(customFontsOpenedMask_ | customFontsFailedMask_)));
        return fontLoadThread_ != nullptr || pending != 0;
    }

    bool forceBitmapFallbackThisFrame() const noexcept {
        return bitmapFallbackConsistentThisFrame_;
    }
    bool consumeLoadFailure() {
        const bool failed = fontLoadFailed_;
        fontLoadFailed_ = false;
        return failed;
    }

    // Text misses are queued by drawImpl and rasterized here on the next frame.
    // This keeps TTF sizing/rasterization and SDL texture creation out of the
    // tile/window traversal that is responsible for presenting the current UI.
    void beginFrame() {
        lastFrameStats_ = frameStats_;
        frameStats_ = FrameStats{};
        if (++frameSerial_ == 0) frameSerial_ = 1;
        newTexturesRemaining_ = NewTextureBudget;
        frameUncachedTextCount_ = 0;
        bitmapFallbackConsistentThisFrame_ =
            previousFrameUncachedTextCount_ > MaxUnstableFontCacheMisses;

        // A newly opened submenu can expose dozens of unseen strings at once.
        // While several visible labels still need raster textures, keep the
        // complete screen on one fallback face. This avoids label-by-label
        // bitmap -> TTF pop-in as the bounded raster queue drains.
        customFaceConsistentThisFrame_ = !customFontPath_.empty() &&
            previousFrameCustomMissCount_ <= MaxUnstableFontCacheMisses;

        pruneStaleRasterJobs();
        pruneObsoleteCustomTextures();
        pumpRasterQueue();
        frameStats_.pendingRasterJobs = rasterQueue_.size();
    }

    // Called after the complete screen has issued its text draw requests.
    // Miss counts are per frame, so continuously changing counters do not
    // permanently force the whole interface into the fallback face.
    void endFrame() noexcept {
        previousFrameCustomMissCount_ = frameCustomMissCount_;
        previousFrameUncachedTextCount_ = frameUncachedTextCount_;
        frameCustomMissCount_ = 0;
    }

    // Custom font bytes are read by the worker. Point sizes are then opened
    // lazily: only sizes actually requested by visible UI text are warmed.
    // This avoids opening eight unused faces on every font change/startup.
    bool pumpWarmup() {
        if (fontLoadThread_ && SDL_AtomicGet(&fontLoadDone_)) {
            SDL_WaitThread(fontLoadThread_, nullptr);
            fontLoadThread_ = nullptr;
            std::vector<Uint8> candidateData;
            std::string candidatePath;
            bool loaded = false;
            FontLoadRequestSnapshot completedRequest{};
            completedRequest.revision=fontLoadExpectedRevision_;
            completedRequest.storageGeneration=fontLoadStorageGeneration_;
            completedRequest.storageValidator=fontLoadStorageGenerationValidator_;
            if (fontLoadMutex_ && SDL_LockMutex(fontLoadMutex_) == 0) {
                candidateData = std::move(fontLoadData_);
                candidatePath = fontLoadResultPath_;
                loaded = fontLoadSuccess_;
                fontLoadRequestedPath_.clear();
                fontLoadResultPath_.clear();
                fontLoadSuccess_ = false;
                SDL_UnlockMutex(fontLoadMutex_);
            }
            // The font bytes are not promoted to the active renderer until
            // both the request revision and captured SD mount generation are
            // revalidated by the owner thread.
            if (!fontLoadRequestIsCurrent(completedRequest)) {
                loaded=false;
                candidateData.clear();
            }
            fontLoadExpectedRevision_=0;
            fontLoadStorageGeneration_=0;
            fontLoadStorageGenerationValidator_=nullptr;

            if (loaded && !candidateData.empty()) {
                SDL_RWops* stream = SDL_RWFromConstMem(
                    candidateData.data(), static_cast<int>(candidateData.size()));
                TTF_Font* candidate = openFontMeasured(stream, fontPixelSize(0));
                const bool candidateHasUiGlyphs = candidate &&
                    desknx::font_glyph::HasRequiredInterfaceGlyphs(
                        [candidate](std::uint32_t codepoint) {
                            return TTF_GlyphIsProvided(
                                candidate, static_cast<Uint16>(codepoint)) != 0;
                        });
                if (candidateHasUiGlyphs) {
                    // A font is not "good" merely because FreeType can open it:
                    // it must cover the app's Latin and Russian UI before the
                    // last-known-good face is replaced.
                    closeCustomFonts();
                    customFontData_ = std::move(candidateData);
                    customFonts_[0] = candidate;
                    customFontPath_ = candidatePath;
                    customWarmupRequestedMask_ = 0x01u;
                    customFontsOpenedMask_ = 0x01u;
                    customFontsFailedMask_ = 0;
                    previousFrameCustomMissCount_ = 0;
                    frameCustomMissCount_ = 0;
                    customFaceConsistentThisFrame_ = false;
                    ++fontGeneration_;
                    if (fontGeneration_ == 0) fontGeneration_ = 1;
                    fittedTextCache_.clear();
                } else {
                    if (candidate) TTF_CloseFont(candidate);
                    fontLoadFailed_ = true;
                }
            } else {
                fontLoadFailed_ = true;
            }
        }

        // Keep the previous working face active until a replacement is fully
        // read and its base face opens successfully.
        if (fontLoadThread_) return true;
        if (customFontPath_.empty() || customFontData_.empty()) return false;

        const std::uint8_t pending = static_cast<std::uint8_t>(
            customWarmupRequestedMask_ &
            static_cast<std::uint8_t>(~(customFontsOpenedMask_ | customFontsFailedMask_)));
        if (pending == 0) return false;

        int index = 0;
        while (index < 8 && (pending & static_cast<std::uint8_t>(1u << index)) == 0)
            ++index;
        if (index >= 8) return false;

        SDL_RWops* stream = SDL_RWFromConstMem(
            customFontData_.data(), static_cast<int>(customFontData_.size()));
        TTF_Font* face = stream
            ? openFontMeasured(stream, fontPixelSize(index)) : nullptr;
        const std::uint8_t bit = static_cast<std::uint8_t>(1u << index);
        if (face) {
            customFonts_[index] = face;
            customFontsOpenedMask_ = static_cast<std::uint8_t>(
                customFontsOpenedMask_ | bit);
        } else {
            // Do not retry a broken point size every frame. Other sizes and
            // the system fallback remain usable.
            customFontsFailedMask_ = static_cast<std::uint8_t>(
                customFontsFailedMask_ | bit);
        }

        const std::uint8_t remaining = static_cast<std::uint8_t>(
            customWarmupRequestedMask_ &
            static_cast<std::uint8_t>(~(customFontsOpenedMask_ | customFontsFailedMask_)));
        return remaining != 0;
    }

    bool draw(const std::string& value, int x, int y, int scale,
              SDL_Color color, int right) {
        return drawImpl(value, x, y, scale, color, x, right, false, 0);
    }

    bool drawCentered(const std::string& value, int centerX, int y, int scale,
                      SDL_Color color, int left, int right) {
        return drawImpl(value, centerX, y, scale, color,
                        left, right, true, centerX);
    }

    bool hasCachedText(const std::string& value,int scale,SDL_Color color,int left,int right) const {
        if(value.empty())return true;
        if(!ttfReady_||!renderer_||value.size()>MaxTextBytes)return false;
        const int maxWidth=std::max(0,right-left);
        if(maxWidth==0)return true;
        const auto exists=[this](const std::string& candidate) {
            return cache_.find(candidate)!=cache_.end() ||
                   emptyTextKeys_.find(candidate)!=emptyTextKeys_.end();
        };
        const std::string systemKey=makeKey(value,scale,color,maxWidth,false);
        if(exists(systemKey))return true;
        return !customFontPath_.empty() &&
            exists(makeKey(value,scale,color,maxWidth,true));
    }

    bool requestText(const std::string& value,int scale,SDL_Color color,int left,int right) {
        if(!ttfReady_||!renderer_||value.empty()||value.size()>MaxTextBytes)return false;
        const int maxWidth=std::max(0,right-left);
        if(maxWidth==0)return true;
        const int fontIndex=std::max(0,std::min(7,scale-1));
        const bool customSelected=!customFontPath_.empty()&&!customFontData_.empty();
        bool queued=false;

        if(customSelected) requestCustomFontIndex(fontIndex);

        // Always queue the shared/system fallback before a custom raster. On
        // Switch this keeps the text legible even while the selected face is
        // still being opened or rasterized.
        const std::string systemKey=makeKey(value,scale,color,maxWidth,false);
        const std::uint8_t systemBit=static_cast<std::uint8_t>(1u<<fontIndex);
        const bool systemFaceUnavailable=(systemFontsFailedMask_&systemBit)!=0;
        if(!systemFaceUnavailable &&
           missingGlyphKeys_.find(systemKey)==missingGlyphKeys_.end() &&
           cache_.find(systemKey)==cache_.end() &&
           emptyTextKeys_.find(systemKey)==emptyTextKeys_.end()) {
            recordUncachedTextMiss();
            queued=enqueueRaster(systemKey,value,scale,maxWidth,color,false)||queued;
        } else if(systemFaceUnavailable && customSelected) {
            const std::string customKey=makeKey(value,scale,color,maxWidth,true);
            if(!customFonts_[fontIndex] ||
               (missingGlyphKeys_.find(customKey)==missingGlyphKeys_.end() &&
                cache_.find(customKey)==cache_.end() &&
                emptyTextKeys_.find(customKey)==emptyTextKeys_.end()))
                recordUncachedTextMiss();
        }

        if(customSelected && customFonts_[fontIndex]) {
            const std::string customKey=makeKey(value,scale,color,maxWidth,true);
            if(missingGlyphKeys_.find(customKey)==missingGlyphKeys_.end() &&
               cache_.find(customKey)==cache_.end() &&
               emptyTextKeys_.find(customKey)==emptyTextKeys_.end())
                queued=enqueueRaster(customKey,value,scale,maxWidth,color,true)||queued;
        }

        return hasCachedText(value,scale,color,left,right)||queued;
    }
    void shutdown() {
        SDL_AtomicSet(&fontLoadCancel_,1);
        const auto nextRevision=desknx::font_load::NextRevision(
            static_cast<std::uint32_t>(SDL_AtomicGet(&fontLoadRevision_)));
        SDL_AtomicSet(&fontLoadRevision_,static_cast<int>(nextRevision));
        if (fontLoadThread_) {
            SDL_WaitThread(fontLoadThread_, nullptr);
            fontLoadThread_ = nullptr;
        }
        rasterQueue_.clear();
        pendingRasterFrames_.clear();
        rasterFailures_.clear();
        emptyTextKeys_.clear();
        missingGlyphKeys_.clear();
        customWarmupRequestedMask_ = 0;
        customFontsOpenedMask_ = 0;
        customFontsFailedMask_ = 0;
        systemFontsFailedMask_ = 0;
        previousFrameCustomMissCount_ = 0;
        frameCustomMissCount_ = 0;
        previousFrameUncachedTextCount_ = 0;
        frameUncachedTextCount_ = 0;
        customFaceConsistentThisFrame_ = false;
        bitmapFallbackConsistentThisFrame_ = false;
        clearCache();
        fittedTextCache_.clear();
        closeFonts();
        customFontData_.clear();
        customFontPath_.clear();
        if (ttfReady_) TTF_Quit();
        ttfReady_ = false;
        if (plReady_) plExit();
        plReady_ = false;
        sharedFont_ = {};
        if (fontLoadMutex_) SDL_DestroyMutex(fontLoadMutex_);
        fontLoadMutex_ = nullptr;
        fontLoadStorageGenerationValidator_=nullptr;
        fontLoadStorageGeneration_=0;
        fontLoadExpectedRevision_=0;
    }

private:
    struct CacheEntry {
        SDL_Texture* texture;
        int width;
        int height;
        int ascent;
        unsigned long long lastUse;
        std::uint64_t fontGeneration{0};
        bool customFace{false};
    };

    struct RasterJob {
        std::string key;
        std::string text;
        int scale{1};
        int maxWidth{0};
        SDL_Color color{255,255,255,255};
        std::uint64_t fontGeneration{0};
        bool customFace{false};
        std::uint64_t rendererGeneration{0};
    };

    struct RasterFailureState {
        std::uint8_t attempts{0};
        std::uint64_t retryAtFrame{0};
        bool terminal{false};
    };

    static constexpr size_t CacheLimit = 512;
    static constexpr size_t FitCacheLimit = 512;
    static constexpr std::size_t MaxPendingRasterJobs = 192;
    static constexpr size_t MaxTextBytes = 2048;
    static constexpr int NewTextureBudget = 3;
    static constexpr int MaxRasterJobsPerFrame = 3;
    static constexpr std::size_t MaxObsoleteFontTexturesPerFrame = 6;
    static constexpr double RasterFrameBudgetMs = 2.5;
    static constexpr std::uint32_t MaxUnstableFontCacheMisses = 2;
    static int fontPixelSize(int index) {
        // Small labels are noticeably clearer at 10 px; larger scale steps
        // retain a consistent, predictable hierarchy for cards and headings.
        return 10 + std::max(0, std::min(7, index)) * 8;
    }

    SDL_Renderer* renderer_{nullptr};
    PlFontData sharedFont_{};
    TTF_Font* fonts_[8]{};
    TTF_Font* customFonts_[8]{};
    std::uint8_t systemFontsFailedMask_{0};
    std::string customFontPath_;
    std::vector<Uint8> customFontData_;
    std::unordered_map<std::string, CacheEntry> cache_;
    std::unordered_map<std::string, std::string> fittedTextCache_;
    std::deque<RasterJob> rasterQueue_;
    std::unordered_map<std::string, std::uint64_t> pendingRasterFrames_;
    std::unordered_set<std::string> emptyTextKeys_;
    std::unordered_set<std::string> missingGlyphKeys_;
    std::unordered_map<std::string, RasterFailureState> rasterFailures_;
    std::uint64_t rendererGeneration_{0};
    std::uint64_t frameSerial_{0};
    unsigned long long clock_{0};
    uint64_t fontGeneration_{1};
    std::uint8_t customWarmupRequestedMask_{0};
    std::uint8_t customFontsOpenedMask_{0};
    std::uint8_t customFontsFailedMask_{0};
    std::uint32_t previousFrameCustomMissCount_{0};
    std::uint32_t frameCustomMissCount_{0};
    std::uint32_t previousFrameUncachedTextCount_{0};
    std::uint32_t frameUncachedTextCount_{0};
    bool customFaceConsistentThisFrame_{false};
    bool bitmapFallbackConsistentThisFrame_{false};
    int newTexturesRemaining_{NewTextureBudget};
    Uint64 performanceFrequency_{0};
    FrameStats frameStats_{};
    FrameStats lastFrameStats_{};
    bool ttfReady_{false};
    bool plReady_{false};
    SDL_Thread* fontLoadThread_{nullptr};
    SDL_mutex* fontLoadMutex_{nullptr};
    SDL_atomic_t fontLoadDone_{};
    SDL_atomic_t fontLoadCancel_{};
    SDL_atomic_t fontLoadRevision_{};
    std::uint32_t fontLoadExpectedRevision_{0};
    std::uint64_t fontLoadStorageGeneration_{0};
    StorageGenerationValidator fontLoadStorageGenerationValidator_{nullptr};
    std::string fontLoadRequestedPath_;
    std::string fontLoadResultPath_;
    std::vector<Uint8> fontLoadData_;
    bool fontLoadSuccess_{false};
    bool fontLoadFailed_{false};
    double lastCacheClearMs_{0.0};
    std::uint32_t lastCacheClearTextures_{0};

    bool fontLoadRequestIsCurrent(const FontLoadRequestSnapshot& request) {
        const bool generationCurrent=request.storageValidator &&
            request.storageValidator(request.storageGeneration);
        return desknx::font_load::IsCurrent(
            request.revision,
            static_cast<std::uint32_t>(SDL_AtomicGet(&fontLoadRevision_)),
            SDL_AtomicGet(&fontLoadCancel_)!=0,
            generationCurrent);
    }

    static int SDLCALL fontLoadWorker(void* context) {
        auto* self = static_cast<FontRenderer*>(context);
        if (!self) return 1;
        if (!self->fontLoadMutex_) {
            SDL_AtomicSet(&self->fontLoadDone_, 1);
            return 1;
        }
        FontLoadRequestSnapshot request{};
        if (SDL_LockMutex(self->fontLoadMutex_) != 0) {
            SDL_AtomicSet(&self->fontLoadDone_, 1);
            return 1;
        }
        request.path = self->fontLoadRequestedPath_;
        SDL_UnlockMutex(self->fontLoadMutex_);
        request.revision = self->fontLoadExpectedRevision_;
        request.storageGeneration = self->fontLoadStorageGeneration_;
        request.storageValidator = self->fontLoadStorageGenerationValidator_;

        // The worker retains this immutable request snapshot until it exits.
        std::vector<Uint8> bytes;
        bool success=false;
        SDL_RWops* file=self->fontLoadRequestIsCurrent(request)
            ?SDL_RWFromFile(request.path.c_str(),"rb"):nullptr;
        if (file) {
            const Sint64 fileSize = SDL_RWsize(file);
            if (fileSize >= 12 &&
                fileSize <= static_cast<Sint64>(desknx::font_load::MaxCustomFontBytes) &&
                self->fontLoadRequestIsCurrent(request)) {
                bytes.resize(static_cast<std::size_t>(fileSize));
                std::size_t offset = 0;
                while (offset < bytes.size()) {
                    if(!self->fontLoadRequestIsCurrent(request))break;
                    const std::size_t chunk=desknx::font_load::NextReadChunk(
                        bytes.size()-offset);
                    const std::size_t got=SDL_RWread(
                        file,bytes.data()+offset,1,chunk);
                    if(got==0)break;
                    offset+=got;
                    if(!self->fontLoadRequestIsCurrent(request))break;
                }
                success=offset==bytes.size() &&
                    self->fontLoadRequestIsCurrent(request) &&
                    desknx::font_file::validate(bytes.data(),bytes.size()) &&
                    self->fontLoadRequestIsCurrent(request);
                if (!success) bytes.clear();
            }
            SDL_RWclose(file);
        }
        if(success && self->fontLoadRequestIsCurrent(request) &&
           SDL_LockMutex(self->fontLoadMutex_)==0) {
            // The owner thread performs one last SD-generation check in
            // pumpWarmup() before this candidate becomes the active font.
            self->fontLoadData_=std::move(bytes);
            self->fontLoadResultPath_=request.path;
            self->fontLoadSuccess_=true;
            SDL_UnlockMutex(self->fontLoadMutex_);
        }
        SDL_AtomicSet(&self->fontLoadDone_, 1);
        return success ? 0 : 1;
    }

    void closeCustomFonts() {
        for (auto*& font : customFonts_) {
            if (font) TTF_CloseFont(font);
            font = nullptr;
        }
    }

    void closeFonts() {
        for (auto*& font : fonts_) {
            if (font) TTF_CloseFont(font);
            font = nullptr;
        }
        closeCustomFonts();
    }

    bool isCustomFace(const TTF_Font* font) const {
        for (const auto* candidate : customFonts_)
            if (candidate == font) return true;
        return false;
    }

    TTF_Font* openFontMeasured(SDL_RWops* stream, int pixelSize) {
        if (!stream) return nullptr;
        const Uint64 started = SDL_GetPerformanceCounter();
        TTF_Font* font = TTF_OpenFontRW(stream, 1, pixelSize);
        const double elapsed = elapsedMs(started, SDL_GetPerformanceCounter());
        frameStats_.fontOpenMs += elapsed;
        frameStats_.maximumFontOpenMs =
            std::max(frameStats_.maximumFontOpenMs, elapsed);
        ++frameStats_.fontOpenOperations;
        return font;
    }

    TTF_Font* systemFontForScale(int index) {
        if (index < 0 || index >= 8) return nullptr;
        if (fonts_[index]) return fonts_[index];
        const std::uint8_t bit=static_cast<std::uint8_t>(1u<<index);
        if((systemFontsFailedMask_&bit)!=0)return nullptr;
        if (!sharedFont_.address ||
            sharedFont_.size > static_cast<u32>(INT_MAX)) {
            systemFontsFailedMask_=static_cast<std::uint8_t>(systemFontsFailedMask_|bit);
            return nullptr;
        }
        SDL_RWops* rw = SDL_RWFromConstMem(
            sharedFont_.address, static_cast<int>(sharedFont_.size));
        if (!rw) {
            systemFontsFailedMask_=static_cast<std::uint8_t>(systemFontsFailedMask_|bit);
            return nullptr;
        }
        fonts_[index] = openFontMeasured(rw, fontPixelSize(index));
        if(!fonts_[index])
            systemFontsFailedMask_=static_cast<std::uint8_t>(systemFontsFailedMask_|bit);
        return fonts_[index];
    }

    TTF_Font* fontForScale(int scale) {
        const int index = std::max(0, std::min(7, scale - 1));
        if (customFonts_[index]) return customFonts_[index];
        return systemFontForScale(index);
    }

    double elapsedMs(Uint64 start, Uint64 finish) const noexcept {
        if (performanceFrequency_ == 0 || finish < start) return 0.0;
        return static_cast<double>(finish - start) * 1000.0 /
               static_cast<double>(performanceFrequency_);
    }

    bool drawImpl(const std::string& value, int x, int y, int scale,
                  SDL_Color color, int left, int right,
                  bool centered, int centerX) {
        if (!ttfReady_ || !renderer_ || value.empty()) return false;
        ++frameStats_.drawCalls;
        const int maxWidth = std::max(0, right - left);
        if (maxWidth == 0) return true;
        if (value.size() > MaxTextBytes) return false;

        const int fontIndex = std::max(0, std::min(7, scale - 1));
        const bool customSelected = !customFontPath_.empty() && !customFontData_.empty();
        const bool customReady = customSelected && customFonts_[fontIndex] != nullptr;
        const Uint64 prepareStarted = SDL_GetPerformanceCounter();

        CacheEntry* entry = nullptr;
        std::string cacheKey;
        if (customSelected) {
            const std::string customKey=makeKey(value,scale,color,maxWidth,true);
            const std::string systemKey=makeKey(value,scale,color,maxWidth,false);
            CacheEntry* customEntry=find(customKey);
            CacheEntry* systemEntry=find(systemKey);
            const std::uint8_t systemBit=static_cast<std::uint8_t>(1u<<fontIndex);
            const bool customKnownEmpty =
                emptyTextKeys_.find(customKey)!=emptyTextKeys_.end();

            const bool customFaceFailed=(customFontsFailedMask_&systemBit)!=0;
            if(!customReady && !customFaceFailed)
                requestCustomFontIndex(fontIndex);
            if((!customReady && !customFaceFailed) ||
               (customReady && !customEntry && !customKnownEmpty)) {
                if(frameCustomMissCount_<=MaxUnstableFontCacheMisses)
                    ++frameCustomMissCount_;
            }

            // Prioritize the system fallback. It gives the interface a stable
            // TTF face while custom rasters are created in the background.
            const bool systemFaceUnavailable=(systemFontsFailedMask_&systemBit)!=0;
            if(!systemEntry && !systemFaceUnavailable &&
               missingGlyphKeys_.find(systemKey)==missingGlyphKeys_.end() &&
               emptyTextKeys_.find(systemKey)==emptyTextKeys_.end()) {
                recordUncachedTextMiss();
                if(!enqueueRaster(systemKey,value,scale,maxWidth,color,false))
                    ++frameStats_.deferredByBudget;
            }
            if(systemFaceUnavailable &&
               (!customReady || (!customEntry && !customKnownEmpty)))
                recordUncachedTextMiss();
            if(!customEntry && !customKnownEmpty && customReady &&
               missingGlyphKeys_.find(customKey)==missingGlyphKeys_.end()) {
                if(!enqueueRaster(customKey,value,scale,maxWidth,color,true))
                    ++frameStats_.deferredByBudget;
            }

            if(customKnownEmpty && customFaceConsistentThisFrame_ && customReady)
                return true;

            if(customFaceConsistentThisFrame_ && customReady && customEntry) {
                entry=customEntry;
                cacheKey=customKey;
            } else if(systemEntry) {
                entry=systemEntry;
                cacheKey=systemKey;
                ++frameStats_.fallbackHits;
                ++frameStats_.customFontFallbackDraws;
            } else if(customReady && customEntry &&
                      (systemFontsFailedMask_&systemBit)!=0) {
                // A missing shared-font service must not hide a valid custom
                // face behind the bitmap safety fallback.
                entry=customEntry;
                cacheKey=customKey;
            }
        } else {
            const std::string systemKey=makeKey(value,scale,color,maxWidth,false);
            entry=find(systemKey);
            if(entry) cacheKey=systemKey;
            if(!entry && emptyTextKeys_.find(systemKey)!=emptyTextKeys_.end()) {
                frameStats_.textPreparationMs +=
                    elapsedMs(prepareStarted, SDL_GetPerformanceCounter());
                return true;
            }
            if(!entry) {
                const std::uint8_t systemBit=static_cast<std::uint8_t>(1u<<fontIndex);
                if((systemFontsFailedMask_&systemBit)==0 &&
                   missingGlyphKeys_.find(systemKey)==missingGlyphKeys_.end()) {
                    recordUncachedTextMiss();
                    ++frameStats_.cacheMisses;
                    if(!enqueueRaster(systemKey,value,scale,maxWidth,color,false))
                        ++frameStats_.deferredByBudget;
                }
            }
        }

        frameStats_.textPreparationMs +=
            elapsedMs(prepareStarted, SDL_GetPerformanceCounter());
        if(bitmapFallbackConsistentThisFrame_) return false;
        if (!entry) {
            ++frameStats_.cacheMisses;
            return false;
        }

        ++frameStats_.cacheHits;
        entry->lastUse = ++clock_;
        const int drawWidth = std::min(entry->width, maxWidth);
        const int destinationX = centered
            ? std::max(left, std::min(right - drawWidth, centerX - drawWidth / 2))
            : x;
        SDL_Rect source{0, 0, drawWidth, entry->height};
        const int baselineAdjustment = entry->customFace && fonts_[fontIndex]
            ? TTF_FontAscent(fonts_[fontIndex]) - entry->ascent : 0;
        SDL_Rect destination{destinationX, y + baselineAdjustment,
                             drawWidth, entry->height};
        if(SDL_RenderCopy(renderer_, entry->texture, &source, &destination)!=0) {
            ++frameStats_.copyFailures;
            if (!cacheKey.empty()) {
                auto failed = cache_.find(cacheKey);
                if (failed != cache_.end()) {
                    if (failed->second.texture)
                        SDL_DestroyTexture(failed->second.texture);
                    cache_.erase(failed);
                }
                recordRasterFailure(cacheKey,
                    desknx::font_raster::FailureKind::TextureCopy);
            }
            return false;
        }
        return true;
    }

    bool rasterRetryAllowed(const std::string& key) const noexcept {
        const auto found = rasterFailures_.find(key);
        if (found == rasterFailures_.end()) return true;
        return desknx::font_raster::shouldAttempt(
            frameSerial_, found->second.retryAtFrame, found->second.terminal);
    }

    void recordRasterFailure(const std::string& key,
                             desknx::font_raster::FailureKind kind) {
        auto found = rasterFailures_.find(key);
        if (found == rasterFailures_.end() && rasterFailures_.size() >= CacheLimit)
            rasterFailures_.erase(rasterFailures_.begin());

        RasterFailureState& state = rasterFailures_[key];
        if (state.attempts < 255) ++state.attempts;
        const auto plan = desknx::font_raster::planNextRetry(kind, state.attempts);
        state.terminal = plan.terminal;
        state.retryAtFrame = desknx::font_raster::retryFrame(
            frameSerial_, plan.delayFrames);
    }

    bool enqueueRaster(const std::string& key, const std::string& value,
                       int scale, int maxWidth, SDL_Color color,
                       bool customFace) {
        if (!rasterRetryAllowed(key)) {
            ++frameStats_.retryDeferred;
            return false;
        }
        auto pending = pendingRasterFrames_.find(key);
        if (pending != pendingRasterFrames_.end()) {
            pending->second = frameSerial_;
            return true;
        }
        if (rasterQueue_.size() >= MaxPendingRasterJobs) return false;
        RasterJob job;
        job.key = key;
        job.text = value;
        job.scale = scale;
        job.maxWidth = maxWidth;
        job.color = color;
        job.fontGeneration = customFace ? fontGeneration_ : 0;
        job.customFace = customFace;
        job.rendererGeneration = rendererGeneration_;
        rasterQueue_.push_back(std::move(job));
        pendingRasterFrames_.emplace(key, frameSerial_);
        ++frameStats_.queuedRequests;
        return true;
    }

    void pruneStaleRasterJobs() {
        if (rasterQueue_.empty() || frameSerial_ <= 1) return;
        const std::uint64_t lastVisibleFrame = frameSerial_ - 1;
        for (auto it = rasterQueue_.begin(); it != rasterQueue_.end();) {
            const auto pending = pendingRasterFrames_.find(it->key);
            if (pending == pendingRasterFrames_.end() ||
                pending->second < lastVisibleFrame) {
                if (pending != pendingRasterFrames_.end())
                    pendingRasterFrames_.erase(pending);
                it = rasterQueue_.erase(it);
                ++frameStats_.staleJobsDiscarded;
            } else {
                ++it;
            }
        }
    }

    void pumpRasterQueue() {
        if (!renderer_ || !ttfReady_ || rasterQueue_.empty()) return;
        const Uint64 started = SDL_GetPerformanceCounter();
        int processed = 0;
        bool openedFontThisFrame = false;

        while (!rasterQueue_.empty() && processed < MaxRasterJobsPerFrame &&
               newTexturesRemaining_ > 0) {
            if (processed > 0 && elapsedMs(started, SDL_GetPerformanceCounter()) >=
                                     RasterFrameBudgetMs)
                break;

            RasterJob job = std::move(rasterQueue_.front());
            rasterQueue_.pop_front();
            if (!desknx::font_raster::isCurrentRendererGeneration(
                    job.rendererGeneration, rendererGeneration_)) {
                pendingRasterFrames_.erase(job.key);
                ++frameStats_.staleJobsDiscarded;
                continue;
            }
            if (job.customFace && job.fontGeneration != fontGeneration_) {
                pendingRasterFrames_.erase(job.key);
                continue;
            }

            const int fontIndex = std::max(0, std::min(7, job.scale - 1));
            TTF_Font* font = job.customFace
                ? customFonts_[fontIndex] : fonts_[fontIndex];
            if (!font && !job.customFace && !openedFontThisFrame) {
                // At most one new system face is opened in a frame. Keep jobs
                // for other scales queued rather than dropping them; otherwise
                // submenu labels can be re-rasterized indefinitely.
                font = systemFontForScale(fontIndex);
                openedFontThisFrame = font != nullptr;
            }
            if (!font) {
                if (job.customFace || openedFontThisFrame) {
                    rasterQueue_.push_front(std::move(job));
                    break;
                }
                // A missing shared face cannot become valid by retrying the
                // same system request. Drop it; a newly warmed custom face will
                // enqueue a distinct generation/key when it becomes available.
                pendingRasterFrames_.erase(job.key);
                ++processed;
                continue;
            }

            if (!desknx::font_glyph::AllGlyphsProvided(
                    job.text, [font](std::uint32_t codepoint) {
                        return TTF_GlyphIsProvided(
                            font, static_cast<Uint16>(codepoint)) != 0;
                    })) {
                // A missing glyph is not a successful text raster. Discard
                // this face's request so drawImpl can use the RU-capable
                // bitmap fallback (or a custom face that covers the text).
                pendingRasterFrames_.erase(job.key);
                if (missingGlyphKeys_.size() >= CacheLimit) missingGlyphKeys_.clear();
                missingGlyphKeys_.insert(job.key);
                ++frameStats_.missingGlyphFallbacks;
                ++processed;
                continue;
            }

            const Uint64 prepareStarted = SDL_GetPerformanceCounter();
            const std::string* fitted =
                &fitToWidth(job.text, font, job.scale, job.maxWidth);
            frameStats_.textPreparationMs +=
                elapsedMs(prepareStarted, SDL_GetPerformanceCounter());
            if (fitted->empty()) {
                pendingRasterFrames_.erase(job.key);
                if (emptyTextKeys_.size() >= CacheLimit) emptyTextKeys_.clear();
                emptyTextKeys_.insert(job.key);
                ++processed;
                continue;
            }

            const Uint64 rasterStarted = SDL_GetPerformanceCounter();
            SDL_Surface* surface =
                TTF_RenderUTF8_Blended(font, fitted->c_str(), job.color);
            const double rasterMs =
                elapsedMs(rasterStarted, SDL_GetPerformanceCounter());
            frameStats_.rasterizationMs += rasterMs;
            frameStats_.maximumRasterizationMs =
                std::max(frameStats_.maximumRasterizationMs, rasterMs);
            if (!surface) {
                ++frameStats_.rasterFailures;
                pendingRasterFrames_.erase(job.key);
                recordRasterFailure(job.key,
                    desknx::font_raster::FailureKind::Raster);
                ++processed;
                continue;
            }

            const int width = surface->w;
            const int height = surface->h;
            const int ascent = TTF_FontAscent(font);
            const Uint64 uploadStarted = SDL_GetPerformanceCounter();
            SDL_Texture* texture =
                SDL_CreateTextureFromSurface(renderer_, surface);
            SDL_FreeSurface(surface);
            const double uploadMs =
                elapsedMs(uploadStarted, SDL_GetPerformanceCounter());
            frameStats_.textureUploadMs += uploadMs;
            frameStats_.maximumTextureUploadMs =
                std::max(frameStats_.maximumTextureUploadMs, uploadMs);
            pendingRasterFrames_.erase(job.key);
            if (!texture) {
                ++frameStats_.uploadFailures;
                recordRasterFailure(job.key,
                    desknx::font_raster::FailureKind::TextureUpload);
                ++processed;
                continue;
            }
            if (SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND) != 0) {
                SDL_DestroyTexture(texture);
                ++frameStats_.uploadFailures;
                recordRasterFailure(job.key,
                    desknx::font_raster::FailureKind::TextureUpload);
                ++processed;
                continue;
            }

            rasterFailures_.erase(job.key);
            (void)insert(job.key, texture, width, height, ascent,
                         job.customFace, job.fontGeneration);
            ++frameStats_.texturesCreated;
            --newTexturesRemaining_;
            ++processed;
        }
    }

    static size_t previousCodePointStart(const std::string& value, size_t end) {
        if (end == 0) return 0;
        size_t pos = end - 1;
        while (pos > 0 &&
               (static_cast<unsigned char>(value[pos]) & 0xC0) == 0x80) --pos;
        return pos;
    }

    const std::string& fitToWidth(const std::string& value, TTF_Font* font,
                                  int scale, int maxWidth) {
        const std::string fitKey = std::to_string(fontGeneration_) + ":" +
            std::to_string(reinterpret_cast<std::uintptr_t>(font)) + ":" +
            std::to_string(scale) + ":" + std::to_string(maxWidth) + ":" + value;
        auto cached = fittedTextCache_.find(fitKey);
        if (cached != fittedTextCache_.end()) return cached->second;

        std::string fitted = value;
        int measuredWidth = 0, measuredHeight = 0;
        if (TTF_SizeUTF8(font, value.c_str(), &measuredWidth, &measuredHeight) == 0 &&
            measuredWidth > maxWidth) {
            const std::string ellipsis = "\xE2\x80\xA6";
            int ellipsisWidth = 0;
            if (TTF_SizeUTF8(font, ellipsis.c_str(), &ellipsisWidth, &measuredHeight) != 0 ||
                ellipsisWidth > maxWidth) {
                fitted.clear();
            } else {
                // Build UTF-8 character boundaries once, then find the longest
                // fitting prefix in logarithmic measurements. This avoids the
                // old O(n^2) repeated substring/measure loop for long filenames.
                std::vector<std::size_t> ends;
                ends.reserve(value.size());
                for (std::size_t pos = 0; pos < value.size();) {
                    std::size_t next = pos + 1;
                    while (next < value.size() &&
                           (static_cast<unsigned char>(value[next]) & 0xC0u) == 0x80u)
                        ++next;
                    ends.push_back(next);
                    pos = next;
                }

                std::size_t low = 0;
                std::size_t high = ends.size();
                while (low < high) {
                    const std::size_t mid = low + (high - low + 1) / 2;
                    const std::size_t cut = mid == 0 ? 0 : ends[mid - 1];
                    std::string candidate = value.substr(0, cut) + ellipsis;
                    const bool fits =
                        TTF_SizeUTF8(font, candidate.c_str(),
                                     &measuredWidth, &measuredHeight) == 0 &&
                        measuredWidth <= maxWidth;
                    if (fits) low = mid;
                    else high = mid - 1;
                }
                const std::size_t cut = low == 0 ? 0 : ends[low - 1];
                fitted = value.substr(0, cut) + ellipsis;
            }
        }

        if (fittedTextCache_.size() >= FitCacheLimit) fittedTextCache_.clear();
        return fittedTextCache_.emplace(fitKey, std::move(fitted)).first->second;
    }

    std::string makeKey(const std::string& text, int scale, SDL_Color c,
                        int maxWidth, bool customFace) const {
        // Key from the draw request rather than the measured/truncated output:
        // cache lookup therefore requires no TTF_SizeUTF8 call on the UI path.
        const std::string identity = customFace
            ? "custom:" + std::to_string(fontGeneration_) : "system";
        return identity + ":" + std::to_string(scale) + ":" +
               std::to_string(maxWidth) + ":" + std::to_string(c.r) + ":" +
               std::to_string(c.g) + ":" + std::to_string(c.b) + ":" +
               std::to_string(c.a) + ":" + text;
    }

    CacheEntry* find(const std::string& key) {
        auto found = cache_.find(key);
        return found == cache_.end() ? nullptr : &found->second;
    }

    CacheEntry* insert(const std::string& key, SDL_Texture* texture,
                        int width, int height, int ascent, bool customFace,
                        std::uint64_t fontGeneration) {
        if (cache_.size() >= CacheLimit) {
            auto oldest = cache_.begin();
            for (auto it = cache_.begin(); it != cache_.end(); ++it) {
                if (it->second.lastUse < oldest->second.lastUse) oldest = it;
            }
            if (oldest->second.texture) {
                const Uint64 destroyStarted = SDL_GetPerformanceCounter();
                SDL_DestroyTexture(oldest->second.texture);
                frameStats_.textureDestroyMs +=
                    elapsedMs(destroyStarted, SDL_GetPerformanceCounter());
            }
            cache_.erase(oldest);
            ++frameStats_.cacheEvictions;
        }
        CacheEntry entry{texture, width, height, ascent, ++clock_,
                         fontGeneration, customFace};
        return &cache_.emplace(key, entry).first->second;
    }

    void pruneObsoleteCustomTextures() {
        std::size_t removed = 0;
        for (auto it = cache_.begin(); it != cache_.end() &&
             removed < MaxObsoleteFontTexturesPerFrame;) {
            const CacheEntry& entry = it->second;
            if (!entry.customFace || entry.fontGeneration == fontGeneration_) {
                ++it;
                continue;
            }
            if (entry.texture) {
                const Uint64 destroyStarted = SDL_GetPerformanceCounter();
                SDL_DestroyTexture(entry.texture);
                frameStats_.textureDestroyMs +=
                    elapsedMs(destroyStarted, SDL_GetPerformanceCounter());
            }
            it = cache_.erase(it);
            ++removed;
            ++frameStats_.obsoleteTexturesPruned;
        }
    }

    void recordUncachedTextMiss() noexcept {
        if(frameUncachedTextCount_ < MaxUnstableFontCacheMisses + 1)
            ++frameUncachedTextCount_;
    }

    void requestCustomFontIndex(int index) {
        if(index<0||index>=8||customFontPath_.empty()||customFontData_.empty())
            return;
        const std::uint8_t bit=static_cast<std::uint8_t>(1u<<index);
        if(customFonts_[index] ||
           (customFontsFailedMask_ & bit)!=0)
            return;
        customWarmupRequestedMask_=static_cast<std::uint8_t>(
            customWarmupRequestedMask_|bit);
    }

    void clearCache() {
        const Uint64 started = SDL_GetPerformanceCounter();
        std::uint32_t destroyed = 0;
        for (auto& pair : cache_) {
            if (pair.second.texture) {
                SDL_DestroyTexture(pair.second.texture);
                ++destroyed;
            }
        }
        cache_.clear();
        lastCacheClearTextures_ = destroyed;
        lastCacheClearMs_ = elapsedMs(started, SDL_GetPerformanceCounter());
    }
};
