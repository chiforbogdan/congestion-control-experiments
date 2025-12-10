#pragma once

#include "api/transport/network_control.h"

namespace webrtc {

class NadaCcNetworkControllerFactory: public NetworkControllerFactoryInterface {
public:
    NadaCcNetworkControllerFactory() = default;
    std::unique_ptr<NetworkControllerInterface> Create(NetworkControllerConfig config) override;
    TimeDelta GetProcessInterval() const override;
};

} // namespace webrtc
