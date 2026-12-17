#include <desknx/NetworkStatus.hpp>
#include <cassert>
#include <cstdio>

int main() {
    using namespace desknx::widgets::network;

    Snapshot snapshot{};
    assert(evaluate(snapshot, 1000).state == State::Loading);

    snapshot.loaded = true;
    assert(evaluate(snapshot, 1000).state == State::Unavailable);
    snapshot.providerAvailable = true;
    assert(evaluate(snapshot, 1000).state == State::Unknown);

    snapshot.updatedAtMs = 100;
    snapshot.internetAvailable = true;
    snapshot.internetConnected = true;
    snapshot.connectionState = ConnectionState::Connected;
    snapshot.linkType = LinkType::WiFi;
    snapshot.wifiAvailable = true;
    snapshot.wifiEnabled = true;
    snapshot.wifiStrength = 2;
    auto view = evaluate(snapshot, 1000);
    assert(view.state == State::Connected);
    assert(view.linkTypeAvailable && view.linkType == LinkType::WiFi);
    assert(view.signalAvailable && view.wifiStrength == 2);

    snapshot.internetConnected = false;
    snapshot.connectionState = ConnectionState::Disconnected;
    assert(evaluate(snapshot, 1000).state == State::NoInternet);
    snapshot.connectionState = ConnectionState::Checking;
    assert(evaluate(snapshot, 1000).state == State::Checking);
    snapshot.connectionState = ConnectionState::Disconnected;

    snapshot.airplaneAvailable = true;
    snapshot.airplaneMode = true;
    assert(evaluate(snapshot, 1000).state == State::AirplaneMode);

    snapshot.airplaneMode = false;
    snapshot.linkType = LinkType::Ethernet;
    view = evaluate(snapshot, 1000);
    assert(view.state == State::NoInternet);
    assert(view.linkType == LinkType::Ethernet);
    assert(!view.signalAvailable);

    snapshot.internetAvailable = false;
    assert(evaluate(snapshot, 1000).state == State::Unknown);

    snapshot.internetAvailable = true;
    snapshot.internetConnected = true;
    snapshot.connectionState = ConnectionState::Connected;
    assert(evaluate(snapshot, 12100).state == State::Connected); // inclusive TTL
    assert(evaluate(snapshot, 12101).state == State::Stale);
    assert(evaluate(snapshot, 99).state == State::Unknown); // future sample
    assert(evaluate(snapshot, 100, 0).state == State::Connected);

    snapshot.wifiStrength = 255;
    view = evaluate(snapshot, 1000);
    assert(view.wifiStrength == 3);

    std::puts("network_widget_snapshot_test: ok");
    return 0;
}
