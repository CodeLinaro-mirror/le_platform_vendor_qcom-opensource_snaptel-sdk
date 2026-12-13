/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include "DataHealthManagerStub.hpp"

#include <chrono>
#include <future>
#include <thread>

#include "common/CommonUtils.hpp"
#include "common/Logger.hpp"

#define DEFAULT_DELAY 100
#define SKIP_CALLBACK -1
#define DATA_HEALTH_STATUS_FILTER "data_health_ssr"
#define DATA_HEALTH_INDICATIONS_FILTER "data_health_indications"

namespace telux {
namespace data {

struct DataHealthManagerStatusState {
    std::mutex mutex;
    telux::common::ServiceStatus status = telux::common::ServiceStatus::SERVICE_UNAVAILABLE;
    telux::common::InitResponseCb initCallback;
    bool initCallbackDelivered = true;
};

struct DataHealthManagerListenerState {
    std::mutex mutex;
    std::weak_ptr<IDataHealthManagerListener> listener;
    std::uint64_t generation = 0;
};

namespace {

void copyConfigToProto(const DataStallConfig &config, ::dataStub::DataStallConfig &protoConfig) {
    protoConfig.set_module(
        static_cast<::dataStub::DataStallNetworkModule>(static_cast<int>(config.module)));
    protoConfig.set_slot_id(config.slotId);
    protoConfig.set_profile_id(config.profileId);
    protoConfig.set_enable_recovery(config.enableRecovery);
    protoConfig.set_enable_recovery_restart(config.enableRecoveryRestart);
    protoConfig.set_recovery_restart_time_duration(config.recoveryRestartTimeDuration);
    protoConfig.set_packet_stats_timer_interval(config.packetStatsTimerInterval);
    auto *extendedConfig = protoConfig.mutable_extended_config();
    extendedConfig->set_active_conn_check_enable(config.extendedConfig.activeConnCheckEnable);
    extendedConfig->set_ping_server_address_v4(config.extendedConfig.pingServerAddressV4);
    extendedConfig->set_ping_server_address_v6(config.extendedConfig.pingServerAddressV6);
    extendedConfig->set_tx_threshold(config.extendedConfig.txThreshold);
    extendedConfig->set_rx_threshold(config.extendedConfig.rxThreshold);
}

void copyProtoToConfig(const ::dataStub::DataStallConfig &protoConfig, DataStallConfig &config) {
    config.module                      = static_cast<DataStallNetworkModule>(protoConfig.module());
    config.slotId                      = protoConfig.slot_id();
    config.profileId                   = protoConfig.profile_id();
    config.enableRecovery              = protoConfig.enable_recovery();
    config.enableRecoveryRestart       = protoConfig.enable_recovery_restart();
    config.recoveryRestartTimeDuration = protoConfig.recovery_restart_time_duration();
    config.packetStatsTimerInterval    = protoConfig.packet_stats_timer_interval();
    config.extendedConfig.activeConnCheckEnable
        = protoConfig.extended_config().active_conn_check_enable();
    config.extendedConfig.pingServerAddressV4
        = protoConfig.extended_config().ping_server_address_v4();
    config.extendedConfig.pingServerAddressV6
        = protoConfig.extended_config().ping_server_address_v6();
    config.extendedConfig.txThreshold = protoConfig.extended_config().tx_threshold();
    config.extendedConfig.rxThreshold = protoConfig.extended_config().rx_threshold();
}

std::shared_ptr<IDataHealthManagerListener> getListener(
    const std::shared_ptr<DataHealthManagerListenerState> &listenerState,
    std::uint64_t expectedGeneration) {
    std::lock_guard<std::mutex> lock(listenerState->mutex);
    if (listenerState->generation != expectedGeneration) {
        return nullptr;
    }
    return listenerState->listener.lock();
}

}  // namespace

DataHealthManagerStub::DataHealthManagerStub()
   : taskQ_(std::make_shared<telux::common::AsyncTaskQueue<void>>())
   , statusState_(std::make_shared<DataHealthManagerStatusState>())
   , listenerState_(std::make_shared<DataHealthManagerListenerState>())
   , clientEventMgr_(telux::common::ClientEventManager::getInstance()) {
    LOG(DEBUG, __FUNCTION__);
}

DataHealthManagerStub::~DataHealthManagerStub() {
    LOG(DEBUG, __FUNCTION__);
    taskQ_ = nullptr;
}

telux::common::Status DataHealthManagerStub::init(telux::common::InitResponseCb callback) {
    LOG(DEBUG, __FUNCTION__);
    auto self = shared_from_this();
    auto task
        = std::async(std::launch::async, [self, callback]() { self->initSync(callback); }).share();
    taskQ_->add(task);
    return telux::common::Status::SUCCESS;
}

void DataHealthManagerStub::initSync(telux::common::InitResponseCb callback) {
    std::lock_guard<std::mutex> lock(initMutex_);
    auto eventStatus
        = clientEventMgr_.registerListener(shared_from_this(), DATA_HEALTH_STATUS_FILTER);
    if (eventStatus != telux::common::Status::SUCCESS
        && eventStatus != telux::common::Status::ALREADY) {
        LOG(ERROR, __FUNCTION__,
            " failed to register HM service-status events: ", static_cast<int>(eventStatus));
    }
    {
        std::lock_guard<std::mutex> stubLock(stubMutex_);
        stub_ = telux::common::CommonUtils::getGrpcStub<::dataStub::DataHealthManager>();
    }

    ::google::protobuf::Empty request;
    ::dataStub::GetServiceStatusReply response;
    grpc::ClientContext context;
    grpc::Status requestStatus;
    {
        std::lock_guard<std::mutex> stubLock(stubMutex_);
        if (stub_) {
            requestStatus = stub_->InitService(&context, request, &response);
        }
    }

    auto serviceStatus = telux::common::ServiceStatus::SERVICE_FAILED;
    int callbackDelay  = DEFAULT_DELAY;
    if (requestStatus.ok()) {
        serviceStatus = static_cast<telux::common::ServiceStatus>(response.service_status());
        callbackDelay = response.delay();
    } else {
        LOG(ERROR, __FUNCTION__, " InitService request failed: ", requestStatus.error_message());
    }

    {
        std::lock_guard<std::mutex> statusLock(statusState_->mutex);
        statusState_->status                = serviceStatus;
        statusState_->initCallback          = callbackDelay == SKIP_CALLBACK ? nullptr : callback;
        statusState_->initCallbackDelivered = !statusState_->initCallback;
    }

    if (callback && callbackDelay != SKIP_CALLBACK) {
        if (callbackDelay > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(callbackDelay));
        }
        if (serviceStatus != telux::common::ServiceStatus::SERVICE_UNAVAILABLE) {
            bool notifyCallback = false;
            {
                std::lock_guard<std::mutex> statusLock(statusState_->mutex);
                if (!statusState_->initCallbackDelivered && statusState_->initCallback) {
                    statusState_->initCallback          = nullptr;
                    statusState_->initCallbackDelivered = true;
                    notifyCallback                      = true;
                }
            }
            if (notifyCallback) {
                callback(serviceStatus);
            }
        }
    }
    // The service-status filter stays registered independently of the application listener so
    // later SERVICE_AVAILABLE indications can complete a pending initialization callback.
}

telux::common::ServiceStatus DataHealthManagerStub::getServiceStatus() {
    std::lock_guard<std::mutex> lock(statusState_->mutex);
    return statusState_->status;
}

telux::common::ErrorCode DataHealthManagerStub::getReadyStub(
    ::dataStub::DataHealthManager::Stub *&stub) {
    stub = nullptr;
    if (getServiceStatus() != telux::common::ServiceStatus::SERVICE_AVAILABLE) {
        return telux::common::ErrorCode::SUBSYSTEM_UNAVAILABLE;
    }
    std::lock_guard<std::mutex> lock(stubMutex_);
    stub = stub_.get();
    return stub ? telux::common::ErrorCode::SUCCESS : telux::common::ErrorCode::INTERNAL_ERR;
}

telux::common::ErrorCode DataHealthManagerStub::setDataStallConfig(const DataStallConfig &config) {
    ::dataStub::DataHealthManager::Stub *stub = nullptr;
    auto error                                = getReadyStub(stub);
    if (error != telux::common::ErrorCode::SUCCESS) {
        return error;
    }

    ::dataStub::DataStallConfig request;
    copyConfigToProto(config, request);
    ::dataStub::DefaultReply response;
    grpc::ClientContext context;
    auto status = stub->SetDataStallConfig(&context, request, &response);
    if (!status.ok()) {
        LOG(ERROR, __FUNCTION__, " request failed: ", status.error_message());
        return telux::common::ErrorCode::INTERNAL_ERR;
    }
    return static_cast<telux::common::ErrorCode>(response.error());
}

telux::common::ErrorCode DataHealthManagerStub::getDataStallConfig(DataStallConfig &config) {
    ::dataStub::DataHealthManager::Stub *stub = nullptr;
    auto error                                = getReadyStub(stub);
    if (error != telux::common::ErrorCode::SUCCESS) {
        return error;
    }

    ::dataStub::GetDataStallConfigRequest request;
    request.set_module(
        static_cast<::dataStub::DataStallNetworkModule>(static_cast<int>(config.module)));
    ::dataStub::GetDataStallConfigReply response;
    grpc::ClientContext context;
    auto status = stub->GetDataStallConfig(&context, request, &response);
    if (!status.ok()) {
        LOG(ERROR, __FUNCTION__, " request failed: ", status.error_message());
        return telux::common::ErrorCode::INTERNAL_ERR;
    }
    error = static_cast<telux::common::ErrorCode>(response.reply().error());
    if (error == telux::common::ErrorCode::SUCCESS) {
        copyProtoToConfig(response.config(), config);
    }
    return error;
}

telux::common::ErrorCode DataHealthManagerStub::enableDataStallDetection(
    bool enable, DataStallNetworkModule module) {
    ::dataStub::DataHealthManager::Stub *stub = nullptr;
    auto error                                = getReadyStub(stub);
    if (error != telux::common::ErrorCode::SUCCESS) {
        return error;
    }

    ::dataStub::EnableDataStallDetectionRequest request;
    request.set_enable(enable);
    request.set_module(static_cast<::dataStub::DataStallNetworkModule>(static_cast<int>(module)));
    ::dataStub::DefaultReply response;
    grpc::ClientContext context;
    auto status = stub->EnableDataStallDetection(&context, request, &response);
    if (!status.ok()) {
        LOG(ERROR, __FUNCTION__, " request failed: ", status.error_message());
        return telux::common::ErrorCode::INTERNAL_ERR;
    }
    return static_cast<telux::common::ErrorCode>(response.error());
}

telux::common::ErrorCode DataHealthManagerStub::getEnabledDataStallModules(
    std::vector<DataStallNetworkModule> &modules) {
    ::dataStub::DataHealthManager::Stub *stub = nullptr;
    auto error                                = getReadyStub(stub);
    if (error != telux::common::ErrorCode::SUCCESS) {
        return error;
    }

    ::google::protobuf::Empty request;
    ::dataStub::GetEnabledDataStallModulesReply response;
    grpc::ClientContext context;
    auto status = stub->GetEnabledDataStallModules(&context, request, &response);
    if (!status.ok()) {
        LOG(ERROR, __FUNCTION__, " request failed: ", status.error_message());
        return telux::common::ErrorCode::INTERNAL_ERR;
    }
    error = static_cast<telux::common::ErrorCode>(response.reply().error());
    if (error == telux::common::ErrorCode::SUCCESS) {
        modules.clear();
        for (const auto module : response.modules()) {
            modules.push_back(static_cast<DataStallNetworkModule>(module));
        }
    }
    return error;
}

telux::common::Status DataHealthManagerStub::registerListener(
    std::weak_ptr<IDataHealthManagerListener> listener) {
    std::lock_guard<std::mutex> registrationLock(appListenerMutex_);
    auto listenerPtr = listener.lock();
    if (!listenerPtr) {
        return telux::common::Status::INVALIDPARAM;
    }
    if (getServiceStatus() != telux::common::ServiceStatus::SERVICE_AVAILABLE) {
        return telux::common::Status::NOTREADY;
    }
    std::uint64_t generation = 0;
    {
        std::lock_guard<std::mutex> lock(listenerState_->mutex);
        if (!listenerState_->listener.expired()) {
            return telux::common::Status::ALREADY;
        }
        listenerState_->listener = listener;
        generation               = ++listenerState_->generation;
    }

    auto eventStatus
        = clientEventMgr_.registerListener(shared_from_this(), DATA_HEALTH_INDICATIONS_FILTER);
    if (eventStatus != telux::common::Status::SUCCESS
        && eventStatus != telux::common::Status::ALREADY) {
        std::lock_guard<std::mutex> lock(listenerState_->mutex);
        if (listenerState_->generation == generation
            && listenerState_->listener.lock() == listenerPtr) {
            listenerState_->listener.reset();
            ++listenerState_->generation;
        }
        return eventStatus;
    }
    return telux::common::Status::SUCCESS;
}

telux::common::Status DataHealthManagerStub::deregisterListener(
    std::weak_ptr<IDataHealthManagerListener> listener) {
    std::lock_guard<std::mutex> registrationLock(appListenerMutex_);
    auto listenerPtr = listener.lock();
    if (!listenerPtr) {
        return telux::common::Status::INVALIDPARAM;
    }
    {
        std::lock_guard<std::mutex> lock(listenerState_->mutex);
        auto registeredListener = listenerState_->listener.lock();
        if (!registeredListener || registeredListener != listenerPtr) {
            return telux::common::Status::NOSUCH;
        }
        listenerState_->listener.reset();
        ++listenerState_->generation;
    }
    auto eventStatus
        = clientEventMgr_.deregisterListener(shared_from_this(), DATA_HEALTH_INDICATIONS_FILTER);
    if (eventStatus == telux::common::Status::NOSUCH) {
        return telux::common::Status::SUCCESS;
    }
    return eventStatus;
}

void DataHealthManagerStub::onEventUpdate(google::protobuf::Any event) {
    std::uint64_t listenerGeneration = 0;
    {
        std::lock_guard<std::mutex> lock(listenerState_->mutex);
        listenerGeneration = listenerState_->generation;
    }
    auto listenerState = listenerState_;
    auto statusState   = statusState_;
    auto task          = std::async(
        std::launch::deferred, [event, listenerState, statusState, listenerGeneration]() {
            dispatchEvent(event, listenerState, statusState, listenerGeneration);
        }).share();
    if (taskQ_->add(task) != telux::common::Status::SUCCESS) {
        LOG(ERROR, __FUNCTION__, " failed to queue HM event dispatch");
    }
}

void DataHealthManagerStub::dispatchEvent(const google::protobuf::Any &anyEvent,
    const std::shared_ptr<DataHealthManagerListenerState> &listenerState,
    const std::shared_ptr<DataHealthManagerStatusState> &statusState,
    std::uint64_t listenerGeneration) {
    ::dataStub::DataHealthEvent event;
    if (!anyEvent.UnpackTo(&event)) {
        LOG(WARNING, __FUNCTION__,
            " ignoring event with unexpected protobuf type: ", anyEvent.type_url());
        return;
    }
    switch (event.payload_case()) {
        case ::dataStub::DataHealthEvent::kServiceStatus: {
            auto serviceStatus = static_cast<telux::common::ServiceStatus>(event.service_status());
            telux::common::InitResponseCb initCallback;
            {
                std::lock_guard<std::mutex> lock(statusState->mutex);
                statusState->status = serviceStatus;
                if (serviceStatus != telux::common::ServiceStatus::SERVICE_UNAVAILABLE
                    && !statusState->initCallbackDelivered && statusState->initCallback) {
                    initCallback                       = statusState->initCallback;
                    statusState->initCallback          = nullptr;
                    statusState->initCallbackDelivered = true;
                }
            }
            if (initCallback) {
                initCallback(serviceStatus);
            }
            if (auto listener = getListener(listenerState, listenerGeneration)) {
                listener->onServiceStatusChange(serviceStatus);
            }
            break;
        }
        case ::dataStub::DataHealthEvent::kDetectionState: {
            auto listener = getListener(listenerState, listenerGeneration);
            if (!listener) {
                break;
            }
            DataStallDetectionState state;
            state.module  = static_cast<DataStallNetworkModule>(event.detection_state().module());
            state.enabled = event.detection_state().enabled();
            state.reason
                = static_cast<DataStallDisablementReason>(event.detection_state().reason());
            listener->onDataStallDetectionStateChanged(state);
            break;
        }
        case ::dataStub::DataHealthEvent::kStallInfo: {
            auto listener = getListener(listenerState, listenerGeneration);
            if (!listener) {
                break;
            }
            DataStallInfo info;
            info.module         = static_cast<DataStallNetworkModule>(event.stall_info().module());
            info.numOfInstances = event.stall_info().num_of_instances();
            info.action         = static_cast<DataStallRecoveryAction>(event.stall_info().action());
            info.reason         = static_cast<DataStallReason>(event.stall_info().reason());
            listener->onDataStallDetected(info);
            break;
        }
        case ::dataStub::DataHealthEvent::kRecoveryStatus: {
            auto listener = getListener(listenerState, listenerGeneration);
            if (!listener) {
                break;
            }
            DataStallRecoveryStatus recoveryStatus;
            recoveryStatus.module
                = static_cast<DataStallNetworkModule>(event.recovery_status().module());
            recoveryStatus.recoveryAction
                = static_cast<DataStallRecoveryAction>(event.recovery_status().recovery_action());
            recoveryStatus.status
                = static_cast<DataStallRecoveryResult>(event.recovery_status().status());
            recoveryStatus.isRecoverable = event.recovery_status().is_recoverable();
            recoveryStatus.reason = static_cast<DataStallReason>(event.recovery_status().reason());
            listener->onDataStallRecoveryTriggered(recoveryStatus);
            break;
        }
        case ::dataStub::DataHealthEvent::kRestartStatus: {
            auto listener = getListener(listenerState, listenerGeneration);
            if (!listener) {
                break;
            }
            DataStallRecoveryRestartStatus restartStatus;
            restartStatus.module
                = static_cast<DataStallNetworkModule>(event.restart_status().module());
            restartStatus.status
                = static_cast<DataStallRestartTimerStatus>(event.restart_status().status());
            restartStatus.reason = static_cast<DataStallReason>(event.restart_status().reason());
            listener->onDataStallRecoveryRestartTimerUpdate(restartStatus);
            break;
        }
        case ::dataStub::DataHealthEvent::PAYLOAD_NOT_SET:
        default:
            LOG(WARNING, __FUNCTION__, " ignoring empty DataHealthManager event");
            break;
    }
}

}  // namespace data
}  // namespace telux
