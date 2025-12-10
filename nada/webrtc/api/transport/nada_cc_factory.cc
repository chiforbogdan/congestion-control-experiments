#include "api/transport/nada_cc_factory.h"
#include "modules/congestion_controller/nada_cc/nada_network_controller.h"
#include "rtc_base/logging.h"

#include <memory>
#include <utility>


namespace webrtc {

std::unique_ptr<NetworkControllerInterface>
NadaCcNetworkControllerFactory::Create(NetworkControllerConfig config) {
  RTC_LOG(LS_INFO) << "DBG RTC factory NADA";
  return std::make_unique<NadaNetworkController>(config);
}

TimeDelta NadaCcNetworkControllerFactory::GetProcessInterval() const {
  const int64_t kUpdateIntervalMs = 5000;
  return TimeDelta::Millis(kUpdateIntervalMs);
}

}  // namespace webrtc

