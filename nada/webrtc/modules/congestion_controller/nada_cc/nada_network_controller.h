#pragma once

#include "api/transport/network_control.h"
#include "api/transport/network_types.h"
#include "api/units/data_rate.h"
#include "api/units/time_delta.h"
#include "api/units/timestamp.h"
#include "sender-based-controller.h"

namespace webrtc {

class NadaNetworkController: public NetworkControllerInterface {
public:
    explicit NadaNetworkController(NetworkControllerConfig config);
    ~NadaNetworkController() override = default;

    NetworkControlUpdate OnNetworkAvailability(NetworkAvailability msg) override;
    NetworkControlUpdate OnNetworkRouteChange(NetworkRouteChange msg) override;
    NetworkControlUpdate OnProcessInterval(ProcessInterval msg) override;
    NetworkControlUpdate OnRemoteBitrateReport(RemoteBitrateReport msg) override;
    NetworkControlUpdate OnRoundTripTimeUpdate(RoundTripTimeUpdate msg) override;
    NetworkControlUpdate OnSentPacket(SentPacket msg) override;
    NetworkControlUpdate OnReceivedPacket(ReceivedPacket) override;
    NetworkControlUpdate OnStreamsConfig(StreamsConfig msg) override;
    NetworkControlUpdate OnTargetRateConstraints(TargetRateConstraints msg) override;
    NetworkControlUpdate OnTransportLossReport(TransportLossReport msg) override;
    NetworkControlUpdate OnTransportPacketsFeedback(TransportPacketsFeedback msg) override;
    NetworkControlUpdate OnNetworkStateEstimate(NetworkStateEstimate) override;

private:
    std::unique_ptr<rmcat::SenderBasedController> mController;
    NetworkControlUpdate CreateUpdate(Timestamp now, DataRate target_rate, TimeDelta rtt);
    PacerConfig GetPacerConfig(DataRate target_rate) const;
};

} // namespace webrtc


