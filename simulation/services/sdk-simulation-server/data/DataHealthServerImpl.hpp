/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#ifndef TELUX_DATA_HEALTH_SERVER_IMPL_HPP
#define TELUX_DATA_HEALTH_SERVER_IMPL_HPP

#include <array>
#include <memory>
#include <mutex>
#include <string>

#include <telux/data/DataHealthManager.hpp>

#include "event/EventService.hpp"
#include "event/ServerEventManager.hpp"
#include "protos/proto-src/data_simulation.grpc.pb.h"

class DataHealthServerImpl final : public dataStub::DataHealthManager::Service,
                                   public IServerEventListener,
                                   public std::enable_shared_from_this<DataHealthServerImpl> {
 public:
    DataHealthServerImpl();

    grpc::Status InitService(grpc::ServerContext *context, const google::protobuf::Empty *request,
        dataStub::GetServiceStatusReply *response) override;
    grpc::Status GetServiceStatus(grpc::ServerContext *context,
        const google::protobuf::Empty *request, dataStub::GetServiceStatusReply *response) override;
    grpc::Status SetDataStallConfig(grpc::ServerContext *context,
        const dataStub::DataStallConfig *request, dataStub::DefaultReply *response) override;
    grpc::Status GetDataStallConfig(grpc::ServerContext *context,
        const dataStub::GetDataStallConfigRequest *request,
        dataStub::GetDataStallConfigReply *response) override;
    grpc::Status EnableDataStallDetection(grpc::ServerContext *context,
        const dataStub::EnableDataStallDetectionRequest *request,
        dataStub::DefaultReply *response) override;
    grpc::Status GetEnabledDataStallModules(grpc::ServerContext *context,
        const google::protobuf::Empty *request,
        dataStub::GetEnabledDataStallModulesReply *response) override;
    void onEventUpdate(eventService::UnsolicitedEvent event) override;

 private:
    // The caller must hold stateMutex_ before calling either state helper.
    bool readModuleStateLocked(
        int module, bool &enabled, bool &recoveryEnabled, bool &recoveryRestartEnabled);
    bool writeDetectionStateLocked(int module, bool enabled);
    void publishEvent(const dataStub::DataHealthEvent &event, const std::string &filter);

    std::mutex stateMutex_;
    std::array<bool, 4> activeRecoveryFlows_{};
    EventService &clientEvent_;
};

#endif  // TELUX_DATA_HEALTH_SERVER_IMPL_HPP
