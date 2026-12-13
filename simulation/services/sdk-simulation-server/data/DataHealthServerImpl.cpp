/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include "DataHealthServerImpl.hpp"

#include <exception>
#include <mutex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "event/ServerEventManager.hpp"
#include "libs/common/CommonUtils.hpp"
#include "libs/common/JsonParser.hpp"
#include "libs/common/Logger.hpp"

#define DATA_HEALTH_API_JSON "api/data/IDataHealthManager.json"
#define DATA_HEALTH_STATE_JSON "system-state/data/IDataHealthManagerState.json"
#define DATA_HEALTH_SUBSYSTEM "IDataHealthManager"
#define DATA_HEALTH_FILTER "data_health"
#define DATA_HEALTH_STATUS_FILTER "data_health_ssr"
#define DATA_HEALTH_INDICATIONS_FILTER "data_health_indications"

namespace {

std::string moduleName(int module) {
    switch (module) {
        case static_cast<int>(telux::data::DataStallNetworkModule::ETHERNET):
            return "ETHERNET";
        case static_cast<int>(telux::data::DataStallNetworkModule::IPA):
            return "IPA";
        case static_cast<int>(telux::data::DataStallNetworkModule::WWAN):
            return "WWAN";
        case static_cast<int>(telux::data::DataStallNetworkModule::WLAN):
            return "WLAN";
        default:
            return "";
    }
}

bool parseInteger(const std::string &token, int &value) {
    try {
        std::size_t parsedLength = 0;
        value                    = std::stoi(token, &parsedLength);
        return parsedLength == token.size();
    } catch (const std::exception &) {
        return false;
    }
}

bool inRange(int value, int minimum, int maximum) {
    return value >= minimum && value <= maximum;
}

void setReply(dataStub::DefaultReply *response, const telux::common::JsonData &data) {
    response->set_error(static_cast<commonStub::ErrorCode>(data.error));
    response->set_status(static_cast<commonStub::Status>(data.status));
    response->set_delay(data.cbDelay);
}

void fillProtoConfig(const Json::Value &state, dataStub::DataStallNetworkModule module,
    dataStub::DataStallConfig *config) {
    config->set_module(module);
    config->set_slot_id(state["slotId"].asInt());
    config->set_profile_id(state["profileId"].asInt());
    config->set_enable_recovery(state["enableRecovery"].asBool());
    config->set_enable_recovery_restart(state["enableRecoveryRestart"].asBool());
    config->set_recovery_restart_time_duration(state["recoveryRestartTimeDuration"].asUInt());
    config->set_packet_stats_timer_interval(state["packetStatsTimerInterval"].asUInt());
    auto *extendedConfig      = config->mutable_extended_config();
    const auto &extendedState = state["extendedConfig"];
    extendedConfig->set_active_conn_check_enable(extendedState["activeConnCheckEnable"].asBool());
    extendedConfig->set_ping_server_address_v4(extendedState["pingServerAddressV4"].asString());
    extendedConfig->set_ping_server_address_v6(extendedState["pingServerAddressV6"].asString());
    extendedConfig->set_tx_threshold(extendedState["txThreshold"].asUInt());
    extendedConfig->set_rx_threshold(extendedState["rxThreshold"].asUInt());
}

void writeProtoConfig(const dataStub::DataStallConfig &config, Json::Value &state) {
    state["slotId"]                                  = config.slot_id();
    state["profileId"]                               = config.profile_id();
    state["enableRecovery"]                          = config.enable_recovery();
    state["enableRecoveryRestart"]                   = config.enable_recovery_restart();
    state["recoveryRestartTimeDuration"]             = config.recovery_restart_time_duration();
    state["packetStatsTimerInterval"]                = config.packet_stats_timer_interval();
    const auto &extendedConfig                       = config.extended_config();
    state["extendedConfig"]["activeConnCheckEnable"] = extendedConfig.active_conn_check_enable();
    state["extendedConfig"]["pingServerAddressV4"]   = extendedConfig.ping_server_address_v4();
    state["extendedConfig"]["pingServerAddressV6"]   = extendedConfig.ping_server_address_v6();
    state["extendedConfig"]["txThreshold"]           = extendedConfig.tx_threshold();
    state["extendedConfig"]["rxThreshold"]           = extendedConfig.rx_threshold();
}

}  // namespace

DataHealthServerImpl::DataHealthServerImpl()
   : clientEvent_(EventService::getInstance()) {
}

grpc::Status DataHealthServerImpl::InitService(grpc::ServerContext *context,
    const google::protobuf::Empty *request, dataStub::GetServiceStatusReply *response) {
    LOG(DEBUG, __FUNCTION__);
    auto status = GetServiceStatus(context, request, response);
    if (status.ok()) {
        auto registrationStatus = ServerEventManager::getInstance().registerListener(
            shared_from_this(), DATA_HEALTH_FILTER);
        if (registrationStatus != telux::common::Status::SUCCESS) {
            LOG(ERROR, __FUNCTION__, " failed to register DataHealth event listener");
            return grpc::Status(grpc::StatusCode::INTERNAL, "Event listener registration failed");
        }
    }
    return status;
}

grpc::Status DataHealthServerImpl::GetServiceStatus(grpc::ServerContext *context,
    const google::protobuf::Empty *request, dataStub::GetServiceStatusReply *response) {
    Json::Value root;
    auto error = JsonParser::readFromJsonFile(root, DATA_HEALTH_API_JSON);
    if (error != telux::common::ErrorCode::SUCCESS) {
        LOG(ERROR, __FUNCTION__, " failed to read DataHealth API JSON");
        return grpc::Status(grpc::StatusCode::NOT_FOUND, "DataHealth API JSON not found");
    }
    auto serviceStatus = telux::common::CommonUtils::mapServiceStatus(
        root[DATA_HEALTH_SUBSYSTEM]["IsSubsystemReady"].asString());
    response->set_service_status(static_cast<dataStub::ServiceStatus>(serviceStatus));
    response->set_delay(root[DATA_HEALTH_SUBSYSTEM]["IsSubsystemReadyDelay"].asInt());
    return grpc::Status::OK;
}

grpc::Status DataHealthServerImpl::SetDataStallConfig(grpc::ServerContext *context,
    const dataStub::DataStallConfig *request, dataStub::DefaultReply *response) {
    std::lock_guard<std::mutex> lock(stateMutex_);
    const auto name = moduleName(static_cast<int>(request->module()));
    telux::common::JsonData data;
    auto error = telux::common::CommonUtils::readJsonData(DATA_HEALTH_API_JSON,
        DATA_HEALTH_STATE_JSON, DATA_HEALTH_SUBSYSTEM, "setDataStallConfig", data);
    if (error != telux::common::ErrorCode::SUCCESS) {
        return grpc::Status(grpc::StatusCode::INTERNAL, "DataHealth JSON read failed");
    }

    if (name.empty() || request->extended_config().tx_threshold() > 255
        || request->extended_config().rx_threshold() > 255
        || (request->module() == dataStub::DATA_STALL_NETWORK_MODULE_WWAN
            && (request->extended_config().tx_threshold() == 0
                || request->extended_config().rx_threshold() == 0))) {
        data.error = telux::common::ErrorCode::INVALID_ARGUMENTS;
    }

    if (data.error == telux::common::ErrorCode::SUCCESS
        && data.stateRootObj[DATA_HEALTH_SUBSYSTEM]["enabled"][name].asBool()) {
        data.error = telux::common::ErrorCode::OPERATION_NOT_ALLOWED;
    }

    if (data.error == telux::common::ErrorCode::SUCCESS) {
        writeProtoConfig(*request, data.stateRootObj[DATA_HEALTH_SUBSYSTEM]["configs"][name]);
        error = JsonParser::writeToJsonFile(data.stateRootObj, DATA_HEALTH_STATE_JSON);
        if (error != telux::common::ErrorCode::SUCCESS) {
            return grpc::Status(grpc::StatusCode::INTERNAL, "DataHealth state write failed");
        }
        activeRecoveryFlows_[static_cast<int>(request->module())] = false;
    }
    setReply(response, data);
    return grpc::Status::OK;
}

grpc::Status DataHealthServerImpl::GetDataStallConfig(grpc::ServerContext *context,
    const dataStub::GetDataStallConfigRequest *request,
    dataStub::GetDataStallConfigReply *response) {
    std::lock_guard<std::mutex> lock(stateMutex_);
    const auto name = moduleName(static_cast<int>(request->module()));
    telux::common::JsonData data;
    auto error = telux::common::CommonUtils::readJsonData(DATA_HEALTH_API_JSON,
        DATA_HEALTH_STATE_JSON, DATA_HEALTH_SUBSYSTEM, "getDataStallConfig", data);
    if (error != telux::common::ErrorCode::SUCCESS) {
        return grpc::Status(grpc::StatusCode::INTERNAL, "DataHealth JSON read failed");
    }
    if (name.empty()) {
        data.error = telux::common::ErrorCode::INVALID_ARGUMENTS;
    }
    if (data.error == telux::common::ErrorCode::SUCCESS) {
        fillProtoConfig(data.stateRootObj[DATA_HEALTH_SUBSYSTEM]["configs"][name],
            request->module(), response->mutable_config());
    }
    setReply(response->mutable_reply(), data);
    return grpc::Status::OK;
}

grpc::Status DataHealthServerImpl::EnableDataStallDetection(grpc::ServerContext *context,
    const dataStub::EnableDataStallDetectionRequest *request, dataStub::DefaultReply *response) {
    std::lock_guard<std::mutex> lock(stateMutex_);
    const auto name = moduleName(static_cast<int>(request->module()));
    telux::common::JsonData data;
    auto error = telux::common::CommonUtils::readJsonData(DATA_HEALTH_API_JSON,
        DATA_HEALTH_STATE_JSON, DATA_HEALTH_SUBSYSTEM, "enableDataStallDetection", data);
    if (error != telux::common::ErrorCode::SUCCESS) {
        return grpc::Status(grpc::StatusCode::INTERNAL, "DataHealth JSON read failed");
    }
    if (name.empty()) {
        data.error = telux::common::ErrorCode::INVALID_ARGUMENTS;
    }
    if (data.error == telux::common::ErrorCode::SUCCESS) {
        data.stateRootObj[DATA_HEALTH_SUBSYSTEM]["enabled"][name] = request->enable();
        error = JsonParser::writeToJsonFile(data.stateRootObj, DATA_HEALTH_STATE_JSON);
        if (error != telux::common::ErrorCode::SUCCESS) {
            return grpc::Status(grpc::StatusCode::INTERNAL, "DataHealth state write failed");
        }

        if (!request->enable()) {
            activeRecoveryFlows_[static_cast<int>(request->module())] = false;
        }

        dataStub::DataHealthEvent event;
        auto *state = event.mutable_detection_state();
        state->set_module(request->module());
        state->set_enabled(request->enable());
        state->set_reason(request->enable()
                              ? dataStub::DATA_STALL_DISABLEMENT_REASON_INVALID
                              : dataStub::DATA_STALL_DISABLEMENT_REASON_USER_TRIGGERED);
        publishEvent(event, DATA_HEALTH_INDICATIONS_FILTER);
    }
    setReply(response, data);
    return grpc::Status::OK;
}

grpc::Status DataHealthServerImpl::GetEnabledDataStallModules(grpc::ServerContext *context,
    const google::protobuf::Empty *request, dataStub::GetEnabledDataStallModulesReply *response) {
    std::lock_guard<std::mutex> lock(stateMutex_);
    telux::common::JsonData data;
    auto error = telux::common::CommonUtils::readJsonData(DATA_HEALTH_API_JSON,
        DATA_HEALTH_STATE_JSON, DATA_HEALTH_SUBSYSTEM, "getEnabledDataStallModules", data);
    if (error != telux::common::ErrorCode::SUCCESS) {
        return grpc::Status(grpc::StatusCode::INTERNAL, "DataHealth JSON read failed");
    }
    if (data.error == telux::common::ErrorCode::SUCCESS) {
        const auto &enabled = data.stateRootObj[DATA_HEALTH_SUBSYSTEM]["enabled"];
        for (int module = static_cast<int>(telux::data::DataStallNetworkModule::ETHERNET);
             module <= static_cast<int>(telux::data::DataStallNetworkModule::WLAN); ++module) {
            const auto name = moduleName(module);
            if (enabled[name].asBool()) {
                response->add_modules(static_cast<dataStub::DataStallNetworkModule>(module));
            }
        }
    }
    setReply(response->mutable_reply(), data);
    return grpc::Status::OK;
}

void DataHealthServerImpl::onEventUpdate(eventService::UnsolicitedEvent event) {
    if (event.filter() != DATA_HEALTH_FILTER) {
        return;
    }

    std::istringstream input(event.event());
    std::string eventName;
    input >> eventName;
    std::vector<std::string> args;
    for (std::string arg; input >> arg;) {
        args.push_back(arg);
    }

    dataStub::DataHealthEvent healthEvent;
    std::unique_lock<std::mutex> stateLock(stateMutex_, std::defer_lock);
    int module = 0;
    int value1 = 0;
    int value2 = 0;
    int value3 = 0;
    int value4 = 0;
    if (eventName == "serviceStatus" && args.size() == 1) {
        const auto status = telux::common::CommonUtils::mapServiceStatus(args[0]);
        healthEvent.set_service_status(static_cast<commonStub::ServiceStatus>(status));
        publishEvent(healthEvent, DATA_HEALTH_STATUS_FILTER);
        return;
    } else if (eventName == "dataStallDetectionStateChanged" && args.size() == 3
               && parseInteger(args[0], module) && parseInteger(args[1], value1)
               && parseInteger(args[2], value2) && inRange(module, 0, 3) && inRange(value1, 0, 1)
               && inRange(value2, 0, 6)) {
        auto *state = healthEvent.mutable_detection_state();
        state->set_module(static_cast<dataStub::DataStallNetworkModule>(module));
        state->set_enabled(value1 != 0);
        state->set_reason(static_cast<dataStub::DataStallDisablementReason>(value2));
        stateLock.lock();
        if (!writeDetectionStateLocked(module, value1 != 0)) {
            LOG(ERROR, __FUNCTION__, " failed to persist detection state for module ", module);
            return;
        }
    } else if (eventName == "dataStallDetected" && args.size() == 4 && parseInteger(args[0], module)
               && parseInteger(args[1], value1) && parseInteger(args[2], value2)
               && parseInteger(args[3], value3) && inRange(module, 0, 3) && value1 >= 0
               && inRange(value2, 0, 11) && inRange(value3, 0, 14)) {
        auto *info = healthEvent.mutable_stall_info();
        info->set_module(static_cast<dataStub::DataStallNetworkModule>(module));
        info->set_num_of_instances(static_cast<uint32_t>(value1));
        info->set_action(static_cast<dataStub::DataStallRecoveryAction>(value2));
        info->set_reason(static_cast<dataStub::DataStallReason>(value3));
        stateLock.lock();
        bool enabled                = false;
        bool recoveryEnabled        = false;
        bool recoveryRestartEnabled = false;
        if (!readModuleStateLocked(module, enabled, recoveryEnabled, recoveryRestartEnabled)
            || !enabled) {
            LOG(DEBUG, __FUNCTION__, " ignoring stall indication for disabled module ", module);
            return;
        }
        if (recoveryEnabled) {
            activeRecoveryFlows_[module] = true;
        }
    } else if (eventName == "dataStallRecoveryTriggered" && args.size() == 5
               && parseInteger(args[0], module) && parseInteger(args[1], value1)
               && parseInteger(args[2], value2) && parseInteger(args[3], value3)
               && parseInteger(args[4], value4) && inRange(module, 0, 3) && inRange(value1, 0, 11)
               && inRange(value2, 0, 3) && inRange(value3, 0, 1) && inRange(value4, 0, 14)) {
        auto *status = healthEvent.mutable_recovery_status();
        status->set_module(static_cast<dataStub::DataStallNetworkModule>(module));
        status->set_recovery_action(static_cast<dataStub::DataStallRecoveryAction>(value1));
        status->set_status(static_cast<dataStub::DataStallRecoveryResult>(value2));
        status->set_is_recoverable(value3 != 0);
        status->set_reason(static_cast<dataStub::DataStallReason>(value4));
        stateLock.lock();
        bool enabled                = false;
        bool recoveryEnabled        = false;
        bool recoveryRestartEnabled = false;
        if (!readModuleStateLocked(module, enabled, recoveryEnabled, recoveryRestartEnabled)
            || !enabled || !recoveryEnabled) {
            LOG(DEBUG, __FUNCTION__, " ignoring recovery indication when detection or recovery is ",
                "disabled for module ", module);
            return;
        }
        if (!activeRecoveryFlows_[module]) {
            LOG(DEBUG, __FUNCTION__, " ignoring recovery indication without an active flow ",
                "for module ", module);
            return;
        }
        if (value2 == static_cast<int>(telux::data::DataStallRecoveryResult::RECOVERY_SUCCESS)) {
            activeRecoveryFlows_[module] = false;
        }
    } else if (eventName == "dataStallRecoveryRestartTimerUpdate" && args.size() == 3
               && parseInteger(args[0], module) && parseInteger(args[1], value1)
               && parseInteger(args[2], value2) && inRange(module, 0, 3) && inRange(value1, 0, 5)
               && inRange(value2, 0, 14)) {
        auto *status = healthEvent.mutable_restart_status();
        status->set_module(static_cast<dataStub::DataStallNetworkModule>(module));
        status->set_status(static_cast<dataStub::DataStallRestartTimerStatus>(value1));
        status->set_reason(static_cast<dataStub::DataStallReason>(value2));
        stateLock.lock();
        bool enabled                = false;
        bool recoveryEnabled        = false;
        bool recoveryRestartEnabled = false;
        if (!readModuleStateLocked(module, enabled, recoveryEnabled, recoveryRestartEnabled)
            || !enabled || !recoveryEnabled || !recoveryRestartEnabled) {
            LOG(DEBUG, __FUNCTION__, " ignoring restart timer indication when detection, ",
                "recovery, or restart is disabled for module ", module);
            return;
        }
        if (!activeRecoveryFlows_[module]) {
            LOG(DEBUG, __FUNCTION__, " ignoring restart timer indication without an active flow ",
                "for module ", module);
            return;
        }
        if (value1 == static_cast<int>(telux::data::DataStallRestartTimerStatus::EXPIRED)
            || value1 == static_cast<int>(telux::data::DataStallRestartTimerStatus::STOPPED)) {
            activeRecoveryFlows_[module] = false;
        }
    } else {
        LOG(WARNING, __FUNCTION__, " ignoring malformed or unsupported event: ", event.event());
        return;
    }
    // Keep state-bound indications serialized with enable/disable operations through delivery.
    publishEvent(healthEvent, DATA_HEALTH_INDICATIONS_FILTER);
}

bool DataHealthServerImpl::readModuleStateLocked(
    int module, bool &enabled, bool &recoveryEnabled, bool &recoveryRestartEnabled) {
    const auto name = moduleName(module);
    if (name.empty()) {
        return false;
    }

    Json::Value root;
    if (JsonParser::readFromJsonFile(root, DATA_HEALTH_STATE_JSON)
        != telux::common::ErrorCode::SUCCESS) {
        return false;
    }
    const auto &managerState = root[DATA_HEALTH_SUBSYSTEM];
    const auto &enabledState = managerState["enabled"][name];
    const auto &configState  = managerState["configs"][name];
    if (!enabledState.isBool() || !configState["enableRecovery"].isBool()
        || !configState["enableRecoveryRestart"].isBool()) {
        return false;
    }
    enabled                = enabledState.asBool();
    recoveryEnabled        = configState["enableRecovery"].asBool();
    recoveryRestartEnabled = configState["enableRecoveryRestart"].asBool();
    return true;
}

bool DataHealthServerImpl::writeDetectionStateLocked(int module, bool enabled) {
    const auto name = moduleName(module);
    if (name.empty()) {
        return false;
    }

    Json::Value root;
    if (JsonParser::readFromJsonFile(root, DATA_HEALTH_STATE_JSON)
        != telux::common::ErrorCode::SUCCESS) {
        return false;
    }
    root[DATA_HEALTH_SUBSYSTEM]["enabled"][name] = enabled;
    if (JsonParser::writeToJsonFile(root, DATA_HEALTH_STATE_JSON)
        != telux::common::ErrorCode::SUCCESS) {
        return false;
    }
    if (!enabled) {
        // Automatic disablement also ends recovery after max instances or duration expiry.
        activeRecoveryFlows_[module] = false;
    }
    return true;
}

void DataHealthServerImpl::publishEvent(
    const dataStub::DataHealthEvent &event, const std::string &filter) {
    // Shared EventService only forwards events to clients subscribed to this filter. Avoid
    // retaining notifications while the application has no HM indication listener registered.
    if (clientEvent_.getClientsForFilter(filter) == 0) {
        LOG(DEBUG, __FUNCTION__, " dropping event because no client is subscribed to ", filter);
        return;
    }
    eventService::EventResponse response;
    response.set_filter(filter);
    response.mutable_any()->PackFrom(event);
    clientEvent_.updateEventQueue(response);
}
