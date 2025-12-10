#include "modules/congestion_controller/nada_cc/nada_network_controller.h"

#include "api/transport/network_control.h"
#include "api/transport/network_types.h"
#include "api/units/data_rate.h"
#include "api/units/time_delta.h"
#include "api/units/timestamp.h"
#include "logging/rtc_event_log/events/rtc_event_bwe_update_delay_based.h"
#include "rtc_base/logging.h"
#include "nada-controller.h"

namespace webrtc {

static constexpr DataRate kDefaultStartRate = DataRate::KilobitsPerSec(2000);
static constexpr DataRate kMinRate = DataRate::KilobitsPerSec(500);
static constexpr DataRate kMaxRate = DataRate::KilobitsPerSec(10000);

NadaNetworkController::NadaNetworkController(NetworkControllerConfig config) {
    RTC_LOG(LS_INFO) << "nada ctor";
    mController = std::make_unique<rmcat::NadaController>();
    mController->setInitBw(kDefaultStartRate.bps());
    mController->setMinBw(kMinRate.bps());
    mController->setMaxBw(kMaxRate.bps());
}

NetworkControlUpdate NadaNetworkController::OnNetworkAvailability(NetworkAvailability msg) {
    RTC_LOG(LS_INFO) << "OnNetworkAvailability network_available:"
                    << msg.network_available;
    if (msg.network_available) {
        return CreateUpdate(msg.at_time, kDefaultStartRate, TimeDelta::Zero());
    }
    return NetworkControlUpdate();
}

NetworkControlUpdate NadaNetworkController::OnNetworkRouteChange(NetworkRouteChange msg) {
    RTC_LOG(LS_INFO) << "OnNetworkRouteChange";
    return CreateUpdate(msg.at_time, kDefaultStartRate, TimeDelta::Zero());
}

NetworkControlUpdate NadaNetworkController::OnProcessInterval(ProcessInterval msg) {
    RTC_LOG(LS_INFO) << "OnProcessInterval";
    // return NetworkControlUpdate();
    
    DataRate target_rate = DataRate::BitsPerSec(mController->getBandwidth (msg.at_time.us()));
    RTC_LOG(LS_INFO) << "OnProcessInterval BW estimated is: " << target_rate.kbps();
    return CreateUpdate(msg.at_time, target_rate, TimeDelta::Zero());
}

NetworkControlUpdate NadaNetworkController::OnRemoteBitrateReport(RemoteBitrateReport msg) {
    RTC_LOG(LS_INFO) << "OnRemoteBitrateReport";
    return NetworkControlUpdate();
}

NetworkControlUpdate NadaNetworkController::OnRoundTripTimeUpdate(RoundTripTimeUpdate msg) {
    RTC_LOG(LS_INFO) << "OnRoundTripTimeUpdate";
    return NetworkControlUpdate();
}

NetworkControlUpdate NadaNetworkController::OnSentPacket(SentPacket msg) {
    RTC_LOG(LS_INFO) << "OnSentPacket seq: " << msg.sequence_number << " size: " << msg.size.bytes();
    auto ret = mController->processSendPacket(msg.send_time.us(), msg.sequence_number, msg.size.bytes());
    if (!ret) {
        RTC_LOG(LS_INFO) << "OnSentPacket error";    
        mController->reset();
    }
    return NetworkControlUpdate();
}

NetworkControlUpdate NadaNetworkController::OnReceivedPacket(ReceivedPacket msg) {
    RTC_LOG(LS_INFO) << "OnReceivedPacket";
    return NetworkControlUpdate();
}

NetworkControlUpdate NadaNetworkController::OnStreamsConfig(StreamsConfig msg) {
    RTC_LOG(LS_INFO) << "OnStreamsConfig";
    return NetworkControlUpdate();
}

NetworkControlUpdate NadaNetworkController::OnTargetRateConstraints(TargetRateConstraints msg) {
     RTC_LOG(LS_INFO) << "OnTargetRateConstraints";
    return NetworkControlUpdate();
}

NetworkControlUpdate NadaNetworkController::OnTransportLossReport(TransportLossReport msg) {
    RTC_LOG(LS_INFO) << "OnTransportLossReport";
    return NetworkControlUpdate();
}

NetworkControlUpdate NadaNetworkController::OnNetworkStateEstimate(NetworkStateEstimate msg) {
    RTC_LOG(LS_INFO) << "OnNetworkStateEstimate";
    return NetworkControlUpdate();
}

NetworkControlUpdate NadaNetworkController::OnTransportPacketsFeedback(TransportPacketsFeedback msg) {
    RTC_LOG(LS_INFO) << "OnTransportPacketsFeedback";
    for (const auto &pkt : msg.packet_feedbacks) {
        RTC_LOG(LS_INFO) << "received pkt seq: " << pkt.sent_packet.sequence_number << "received: " << pkt.IsReceived() << " time:" << pkt.receive_time.us();
        const auto ret = mController->processFeedback(msg.feedback_time.us(), pkt.sent_packet.sequence_number, pkt.receive_time.us(), /* ecn */ 0);
        if (!ret) {
            RTC_LOG(LS_INFO) << "OnTransportPacketsFeedback had to reset controller";
            mController->reset();
            return NetworkControlUpdate();
        }
    }
    DataRate target_rate = DataRate::BitsPerSec(mController->getBandwidth (msg.feedback_time.us()));
    uint64_t rtt = 0;
    mController->getCurrentRTT(rtt);
    RTC_LOG(LS_INFO) << "BW estimated is: " << target_rate.kbps() << " rtt: " << rtt;
    return CreateUpdate(msg.feedback_time, target_rate, TimeDelta::Micros(rtt));
}

NetworkControlUpdate NadaNetworkController::CreateUpdate(Timestamp now, DataRate target_rate, TimeDelta rtt) {
    TargetTransferRate target_rate_msg;
    target_rate_msg.at_time = now;
    target_rate_msg.target_rate = target_rate;

    target_rate_msg.network_estimate.at_time = now;
    target_rate_msg.network_estimate.round_trip_time = rtt;
    target_rate_msg.network_estimate.bwe_period = TimeDelta::Millis(25);

    NetworkControlUpdate update;
    update.target_rate = target_rate_msg;
    update.pacer_config = GetPacerConfig(target_rate);

    return update;
}

PacerConfig NadaNetworkController::GetPacerConfig(DataRate target_rate) const {
  const double kPacingRateFactor = 1.5;
  return {
      .data_window = kPacingRateFactor * target_rate * TimeDelta::Seconds(1),
      .time_window = TimeDelta::Seconds(1),
  };
}

} // namespace webrtc
