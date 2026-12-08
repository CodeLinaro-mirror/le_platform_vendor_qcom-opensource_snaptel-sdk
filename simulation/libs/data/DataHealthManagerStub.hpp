/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#ifndef TELUX_DATA_DATAHEALTHMANAGERSTUB_HPP
#define TELUX_DATA_DATAHEALTHMANAGERSTUB_HPP

#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include <telux/common/CommonDefines.hpp>
#include <telux/data/DataHealthManager.hpp>

#include "common/AsyncTaskQueue.hpp"
#include "common/event-manager/ClientEventManager.hpp"
#include "protos/proto-src/data_simulation.grpc.pb.h"

namespace telux {
namespace data {

struct DataHealthManagerStatusState;
struct DataHealthManagerListenerState;

class DataHealthManagerStub : public IDataHealthManager,
                              public telux::common::IEventListener,
                              public std::enable_shared_from_this<DataHealthManagerStub> {
 public:
    DataHealthManagerStub();
    ~DataHealthManagerStub();

    telux::common::ServiceStatus getServiceStatus() override;
    telux::common::ErrorCode setDataStallConfig(const DataStallConfig &config) override;
    telux::common::ErrorCode getDataStallConfig(DataStallConfig &config) override;
    telux::common::ErrorCode enableDataStallDetection(
        bool enable, DataStallNetworkModule module) override;
    telux::common::ErrorCode getEnabledDataStallModules(
        std::vector<DataStallNetworkModule> &modules) override;
    telux::common::Status registerListener(
        std::weak_ptr<IDataHealthManagerListener> listener) override;
    telux::common::Status deregisterListener(
        std::weak_ptr<IDataHealthManagerListener> listener) override;

    telux::common::Status init(telux::common::InitResponseCb callback);
    void onEventUpdate(google::protobuf::Any event) override;

 private:
    void initSync(telux::common::InitResponseCb callback);
    telux::common::ErrorCode getReadyStub(::dataStub::DataHealthManager::Stub *&stub);
    static void dispatchEvent(const google::protobuf::Any &event,
        const std::shared_ptr<DataHealthManagerListenerState> &listenerState,
        const std::shared_ptr<DataHealthManagerStatusState> &statusState,
        std::uint64_t listenerGeneration);

    std::mutex initMutex_;
    std::mutex stubMutex_;
    std::mutex appListenerMutex_;
    std::unique_ptr<::dataStub::DataHealthManager::Stub> stub_;
    std::shared_ptr<telux::common::AsyncTaskQueue<void>> taskQ_;
    std::shared_ptr<DataHealthManagerStatusState> statusState_;
    std::shared_ptr<DataHealthManagerListenerState> listenerState_;
    telux::common::ClientEventManager &clientEventMgr_;
};

}  // namespace data
}  // namespace telux

#endif  // TELUX_DATA_DATAHEALTHMANAGERSTUB_HPP
