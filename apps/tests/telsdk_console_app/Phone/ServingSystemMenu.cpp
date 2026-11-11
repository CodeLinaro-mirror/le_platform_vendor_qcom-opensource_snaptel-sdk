/*
 *  Copyright (c) 2018-2021, The Linux Foundation. All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions are
 *  met:
 *    * Redistributions of source code must retain the above copyright
 *      notice, this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above
 *      copyright notice, this list of conditions and the following
 *      disclaimer in the documentation and/or other materials provided
 *      with the distribution.
 *    * Neither the name of The Linux Foundation nor the names of its
 *      contributors may be used to endorse or promote products derived
 *      from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 *  WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 *  MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 *  ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 *  BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 *  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 *  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 *  BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 *  WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 *  OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 *  IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 * Changes from Qualcomm Technologies, Inc. are provided under the following license:
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include <chrono>
#include <future>
#include <iostream>
#include <limits>
#include <memory>
#include <vector>
#include <string>
#include <sstream>

#include <telux/tel/PhoneFactory.hpp>

#include "MyServingSystemHandler.hpp"
#include "ServingSystemMenu.hpp"
#include "Utils.hpp"

#define INVALID -1
#define GSM_RAT 1
#define WCDMA_RAT 2
#define LTE_RAT 3
#define NR_SA_RAT 4
#define NR_NSA_RAT 5

ServingSystemMenu::ServingSystemMenu(std::string appName, std::string cursor)
   : ConsoleApp(appName, cursor) {
}

ServingSystemMenu::~ServingSystemMenu() {
    for (auto index = 0; index < servingSystemMgrs_.size(); index++) {
        servingSystemMgrs_[index]->deregisterListener(servingSystemListener_);
        servingSystemMgrs_[index] = nullptr;
    }
    if (servingSystemListener_) {
        servingSystemListener_ = nullptr;
    }
}

bool ServingSystemMenu::init() {

    //  Get the PhoneFactory and ServingSystemManager instances.
    auto &phoneFactory = telux::tel::PhoneFactory::getInstance();
    std::promise<telux::common::ServiceStatus> prom;
    auto phoneManager = phoneFactory.getPhoneManager(
        [&](telux::common::ServiceStatus status) { prom.set_value(status); });
    servingSystemListener_ = std::make_shared<MyServingSystemListener>();
    if (!phoneManager) {
        std::cout << "ERROR - Failed to get Phone Manager \n";
        return false;
    }
    std::vector<int> phoneIds;
    telux::common::ServiceStatus phoneMgrStatus = phoneManager->getServiceStatus();
    if (phoneMgrStatus != telux::common::ServiceStatus::SERVICE_AVAILABLE) {
        std::cout << "Phone Manager subsystem is not ready, Please wait \n";
    }
    phoneMgrStatus = prom.get_future().get();
    if (phoneMgrStatus == telux::common::ServiceStatus::SERVICE_AVAILABLE) {
        std::cout << "Phone Manager subsystem is ready \n";
        telux::common::Status status = phoneManager->getPhoneIds(phoneIds);
        if (status == telux::common::Status::SUCCESS) {
            for (auto index = 1; index <= phoneIds.size(); index++) {
                std::promise<telux::common::ServiceStatus> prom;
                // Get the serving system manager instances
                auto servingSystemMgr = phoneFactory.getServingSystemManager(
                    index, [&](telux::common::ServiceStatus status) { prom.set_value(status); });
                if (!servingSystemMgr) {
                    std::cout << "ERROR - Failed to get Serving System manager instance \n";
                    return false;
                }

                std::cout << "Waiting for Serving System Manager to be ready on slotId " << index
                          << "\n";
                telux::common::ServiceStatus servSysMgrStatus = prom.get_future().get();
                if (servSysMgrStatus == telux::common::ServiceStatus::SERVICE_AVAILABLE) {
                    std::cout << "Serving System subsystem is ready on slotId " << index << "\n";
                    servingSystemMgrs_.emplace_back(servingSystemMgr);
                } else {
                    std::cout << "ERROR - Unable to initialize Serving System subsystem on slotId "
                              << index << std::endl;
                    return false;
                }
            }
        }

        for (auto index = 0; index < servingSystemMgrs_.size(); index++) {
            auto status = servingSystemMgrs_[index]->registerListener(servingSystemListener_);
            if (status != telux::common::Status::SUCCESS
                && status != telux::common::Status::ALREADY) {
                std::cout << "Failed to registerListener for Serving system Manager"
                          << "\n";
                return false;
            }
        }
        std::cout << "NOTE: Registered all notifications by default, use menu items 25 and 26 "
                  << " to control optional notifications registration and deregistration"
                  << std::endl;

        std::shared_ptr<ConsoleAppCommand> getRatModePreferenceCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("1", "Get_RAT_mode_preference",
                {},
                std::bind(&ServingSystemMenu::getRatModePreference, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> setRatModePreferenceCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("2", "Set_RAT_mode_preference",
                {},
                std::bind(&ServingSystemMenu::setRatModePreference, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getServiceDomainPreferenceCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("3", "Get_service_domain_preference", {},
                    std::bind(&ServingSystemMenu::getServiceDomainPreference, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> setServiceDomainPreferenceCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("4", "Set_service_domain_preference", {},
                    std::bind(&ServingSystemMenu::setServiceDomainPreference, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getSystemInfoCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("5", "Get_Serving_System_Information", {},
                    std::bind(&ServingSystemMenu::getSystemInfo, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getDcStatusCommand = std::make_shared<ConsoleAppCommand>(
            ConsoleAppCommand("6", "Get_NR_Dual_Connectivity_Status", {},
                std::bind(
                    &ServingSystemMenu::getDualConnectivityStatus, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> reqNetworkTimeCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("7",
                "Request_Network_Info_Time", {},
                std::bind(&ServingSystemMenu::requestNetworkInfo, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> reqRFBandInfoCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("8", "Request_RF_Band_Info", {},
                std::bind(&ServingSystemMenu::requestRFBandInfo, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getRejectInfoCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("9",
                "Get_Network_Reject_Information", {},
                std::bind(&ServingSystemMenu::getNetworkRejectInfo, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getCallBarringInfoCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("10",
                "Get_Call_Barring_Information", {},
                std::bind(&ServingSystemMenu::getCallBarringInfo, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getSmsCapabilityCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("11", "Get_SMS_Capability", {},
                std::bind(&ServingSystemMenu::getSmsCapability, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getLteCsCapabilityCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("12", "Get_LTE_CS_Capability",
                {},
                std::bind(&ServingSystemMenu::getLteCsCapability, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> requestRFBandCapabilityCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("13", "Request_RF_Band_Capability", {},
                    std::bind(
                        &ServingSystemMenu::requestRFBandCapability, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> requestRFBandPrefCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("14", "Request_RF_Band_Preferences", {},
                    std::bind(&ServingSystemMenu::requestRFBandPref, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> setRFBandPrefCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("15", "Set_RF_Band_Preferences",
                {}, std::bind(&ServingSystemMenu::setRFBandPref, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> reqSib16NetworkTimeCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("16", "Request_LTE_SIB16_Network_Time_Info", {},
                    std::bind(&ServingSystemMenu::requestLteSib16NetworkTimeInfo, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> reqNr5gRrcUtcTimeCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("17", "Request_NR5G_RRC_UTC_Time_Info", {},
                    std::bind(&ServingSystemMenu::requestNr5gRrcUtcTimeInfo, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> setHplmnSearchTimeCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("18", "Set_HPLMN_Search_Time",
                {},
                std::bind(&ServingSystemMenu::setHplmnSearchTime, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getHplmnSearchTimeCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("19", "Get_HPLMN_Search_Time",
                {},
                std::bind(&ServingSystemMenu::getHplmnSearchTime, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> reqRrcStateCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("20", "Get_RRC_State", {},
                std::bind(&ServingSystemMenu::requestRrcState, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getVoiceDomainPreferenceCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("21", "Get_voice_domain_preference", {},
                    std::bind(&ServingSystemMenu::getVoiceDomainPreference, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> setVoiceDomainPreferenceCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("22", "Set_voice_domain_preference", {},
                    std::bind(&ServingSystemMenu::setVoiceDomainPreference, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getDrxConfigCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("23", "Get_DRX_config", {},
                std::bind(&ServingSystemMenu::getDrxConfig, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> setDrxConfigCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("24", "Set_DRX_config", {},
                std::bind(&ServingSystemMenu::setDrxConfig, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> registerListenerCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("25", "Register_Notifications",
                {}, std::bind(&ServingSystemMenu::registerListener, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> deRegisterListenerCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("26",
                "Deregister_Notifications", {},
                std::bind(&ServingSystemMenu::deregisterListener, this, std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getSystemInfoNotificationFilterCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("27", "Get_SystemInfo_Notification_Filter", {},
                    std::bind(&ServingSystemMenu::getSystemInfoNotificationFilter, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> setSystemInfoNotificationFilterCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("28", "Set_SystemInfo_Notification_Filter", {},
                    std::bind(&ServingSystemMenu::setSystemInfoNotificationFilter, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getLteConnectedModeRsrpConfigCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("29", "Get_LTE_Connected_Mode_RSRP_Config", {},
                    std::bind(&ServingSystemMenu::getLteConnectedModeRsrpConfig, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> setLteConnectedModeRsrpConfigCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("30", "Set_LTE_Connected_Mode_RSRP_Config", {},
                    std::bind(&ServingSystemMenu::setLteConnectedModeRsrpConfig, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> getLteIdleModeRsrpConfigCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("31", "Get_LTE_Idle_Mode_RSRP_Config", {},
                    std::bind(&ServingSystemMenu::getLteIdleModeRsrpConfig, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> setLteIdleModeRsrpConfigCommand
            = std::make_shared<ConsoleAppCommand>(
                ConsoleAppCommand("32", "Set_LTE_Idle_Mode_RSRP_Config", {},
                    std::bind(&ServingSystemMenu::setLteIdleModeRsrpConfig, this,
                        std::placeholders::_1)));
        std::shared_ptr<ConsoleAppCommand> selectSimSlotCommand
            = std::make_shared<ConsoleAppCommand>(ConsoleAppCommand("33", "Select_sim_slot", {},
                std::bind(&ServingSystemMenu::selectSimSlot, this, std::placeholders::_1)));

        std::vector<std::shared_ptr<ConsoleAppCommand>> commandsListNetworkSubMenu = {
            getRatModePreferenceCommand, setRatModePreferenceCommand,
            getServiceDomainPreferenceCommand, setServiceDomainPreferenceCommand,
            getSystemInfoCommand, getDcStatusCommand, reqNetworkTimeCommand, reqRFBandInfoCommand,
            getRejectInfoCommand, getCallBarringInfoCommand, getSmsCapabilityCommand,
            getLteCsCapabilityCommand, requestRFBandCapabilityCommand, requestRFBandPrefCommand,
            setRFBandPrefCommand, reqSib16NetworkTimeCommand, reqNr5gRrcUtcTimeCommand,
            setHplmnSearchTimeCommand, getHplmnSearchTimeCommand, reqRrcStateCommand,
            getVoiceDomainPreferenceCommand, setVoiceDomainPreferenceCommand, getDrxConfigCommand,
            setDrxConfigCommand, registerListenerCommand, deRegisterListenerCommand,
            getSystemInfoNotificationFilterCommand, setSystemInfoNotificationFilterCommand,
            getLteConnectedModeRsrpConfigCommand, setLteConnectedModeRsrpConfigCommand,
            getLteIdleModeRsrpConfigCommand, setLteIdleModeRsrpConfigCommand};

        if (servingSystemMgrs_.size() > 1) {
            commandsListNetworkSubMenu.emplace_back(selectSimSlotCommand);
        }

        addCommands(commandsListNetworkSubMenu);
        ConsoleApp::displayMenu();
    } else {
        std::cout << " PhoneManager is NULL, failed to initialize ServingSystemMenu" << std::endl;
        return false;
    }
    return true;
}

void ServingSystemMenu::getRatModePreference(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        auto ret = servingSystemMgr->requestRatPreference(
            MyRatPreferenceResponseCallback::ratPreferenceResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nGet RAT mode preference request sent successfully\n";
        } else {
            std::cout << "\nGet RAT mode preference request failed \n";
        }
    }
}

void ServingSystemMenu::setRatModePreference(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        char delimiter = '\n';
        std::string preference;
        telux::tel::RatPreference pref;
        std::vector<int> options;
        std::cout << "Available RAT mode preferences: \n"
                     "(0 - CDMA_1X\n 1 - CDMA_EVDO\n 2 - GSM\n 3 - WCDMA\n 4 - LTE\n 5 - TDSCDMA\n"
                  << " 6 - NR5G_COMBINED\n 7 - NR5G_NSA\n 8 - NR5G_SA\n 9 - NB1_NTN) \n\n";
        std::cout
            << "Enter RAT mode preferences\n(For example: enter 2,4 to prefer GSM & LTE mode): ";
        std::getline(std::cin, preference, delimiter);

        std::stringstream ss(preference);
        int i = INVALID;
        while (ss >> i) {
            options.push_back(i);
            if (ss.peek() == ',' || ss.peek() == ' ')
                ss.ignore();
        }

        for (auto &opt : options) {
            if (opt >= 0 && opt <= 9) {
                try {
                    pref.set(opt);
                } catch (const std::exception &e) {
                    std::cout << "ERROR: invalid input, please enter numerical values " << opt
                              << std::endl;
                }
            } else {
                std::cout << "Preference should not be out of range" << std::endl;
            }
        }
        auto ret = servingSystemMgr->setRatPreference(
            pref, MyServingSystemResponsecallback::servingSystemResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nSet RAT mode preference request sent successfully\n";
        } else {
            std::cout << "\nSet RAT mode preference request failed \n";
        }
    }
}

void ServingSystemMenu::getServiceDomainPreference(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        auto ret = servingSystemMgr->requestServiceDomainPreference(
            MyServiceDomainPrefResponseCallback::serviceDomainPrefResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nGet service domain preference request sent successfully\n";
        } else {
            std::cout << "\nGet service domain preference request failed \n";
        }
    }
}

void ServingSystemMenu::setServiceDomainPreference(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        std::string serviceDomain;
        int opt = -1;
        std::cout << "Enter service domain preference: (0 - CS, 1 - PS, 2 - CS/PS): ";
        std::cin >> serviceDomain;
        if (!serviceDomain.empty()) {
            try {
                opt = std::stoi(serviceDomain);
            } catch (const std::exception &e) {
                std::cout << "ERROR: invalid input " << opt << std::endl;
            }
        } else {
            std::cout << "Service domain should not be empty";
        }
        telux::tel::ServiceDomainPreference domainPref
            = static_cast<telux::tel::ServiceDomainPreference>(opt);
        auto ret = servingSystemMgr->setServiceDomainPreference(
            domainPref, MyServingSystemResponsecallback::servingSystemResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nSet service domain preference request sent successfully\n";
        } else {
            std::cout << "\nSet service domain preference request failed \n";
        }
    }
}

void ServingSystemMenu::getVoiceDomainPreference(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::VoiceDomainPreference preference = telux::tel::VoiceDomainPreference::UNKNOWN;
        auto error = servingSystemMgr->getVoiceDomainPreference(preference);
        if (error == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\n getVoiceDomainPreference is successful.\n Voice domain is "
                      << MyServingSystemHelper::getVoiceDomainPref(preference) << std::endl;
        } else {
            std::cout
                << "\n getVoiceDomainPreference failed, ErrorCode: " << static_cast<int>(error)
                << ", description: " << Utils::getErrorCodeAsString(error) << std::endl;
        }
    }
}

void ServingSystemMenu::setVoiceDomainPreference(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        std::string voiceDomain;
        char delimiter = '\n';
        int opt        = -1;
        std::cout << "Enter voice domain preference: (0 - CS_ONLY, 1 - PS_ONLY, 2 - CS_PREF, "
                     "3 - PS_PREF): ";
        std::getline(std::cin, voiceDomain, delimiter);
        if (!voiceDomain.empty()) {
            try {
                opt = std::stoi(voiceDomain);
            } catch (const std::exception &e) {
                std::cout << "ERROR: invalid input " << opt << std::endl;
            }
        } else {
            std::cout << "Voice domain should not be empty";
        }
        telux::tel::VoiceDomainPreference voicePref
            = static_cast<telux::tel::VoiceDomainPreference>(opt);
        auto error = servingSystemMgr->setVoiceDomainPreference(voicePref);
        if (error == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\n setVoiceDomainPreference is successful \n" << std::endl;
        } else {
            std::cout
                << "\n setVoiceDomainPreference failed, ErrorCode: " << static_cast<int>(error)
                << ", description: " << Utils::getErrorCodeAsString(error) << std::endl;
        }
    }
}

void ServingSystemMenu::getDrxConfig(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::DrxConfig config = telux::tel::DrxConfig::UNKNOWN;
        auto error                   = servingSystemMgr->getDrxConfig(config);
        if (error == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\n getDrxConfig is successful.\n DRX cycle is "
                      << MyServingSystemHelper::getDrxConfig(config) << std::endl;
        } else {
            std::cout << "\n getDrxConfig failed, ErrorCode: " << static_cast<int>(error)
                      << ", description: " << Utils::getErrorCodeAsString(error) << std::endl;
        }
    }
}

void ServingSystemMenu::setDrxConfig(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        std::string drxCycle;
        int opt = -1;
        std::cout << "Enter DRX cycle: (6 - 320ms, 7 - 640ms, 8 - 1280ms, 9 - 2560ms): ";
        std::cin >> drxCycle;
        if (!drxCycle.empty()) {
            try {
                opt = std::stoi(drxCycle);
            } catch (const std::exception &e) {
                std::cout << "ERROR: invalid input " << opt << std::endl;
            }
        } else {
            std::cout << "DRX cycle should not be empty";
        }
        telux::tel::DrxConfig config = static_cast<telux::tel::DrxConfig>(opt);
        auto error                   = servingSystemMgr->setDrxConfig(config);
        if (error == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\n setDrxConfig is successful \n" << std::endl;
        } else {
            std::cout << "\n setDrxConfig failed, ErrorCode: " << static_cast<int>(error)
                      << ", description: " << Utils::getErrorCodeAsString(error) << std::endl;
        }
    }
}

void ServingSystemMenu::getSystemInfo(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::ServingSystemInfo sysInfo;
        auto status = servingSystemMgr->getSystemInfo(sysInfo);
        if (status == telux::common::Status::SUCCESS) {
            std::cout
                << "\n getSystemInfo is successful"
                << "\n Serving RAT is " << MyServingSystemHelper::getRadioTechnology(sysInfo.rat)
                << "\n Service domain is" << MyServingSystemHelper::getServiceDomain(sysInfo.domain)
                << "\n Service state is " << MyServingSystemHelper::getServiceState(sysInfo.state)
                << std::endl;
        } else {
            std::cout << "\n getSystemInfo failed, status: " << static_cast<int>(status);
        }
    }
}

void ServingSystemMenu::selectSimSlot(std::vector<std::string> userInput) {
    std::string slotSelection;
    char delimiter = '\n';

    std::cout << "Enter the desired SIM slot (1-Primary, 2-Secondary): ";
    std::getline(std::cin, slotSelection, delimiter);

    if (!slotSelection.empty()) {
        try {
            int slot = std::stoi(slotSelection);
            if (slot > MAX_SLOT_ID || slot < DEFAULT_SLOT_ID) {
                std::cout << "Invalid slot entered, using default slot" << std::endl;
                slot_ = DEFAULT_SLOT_ID;
            } else {
                slot_ = slot;
                std::cout << "Successfully changed to slot " << slot << std::endl;
            }
        } catch (const std::exception &e) {
            std::cout
                << "ERROR: invalid input, please enter a numerical value. INPUT: " << slotSelection
                << std::endl;
            return;
        }
    } else {
        std::cout << "Empty input, enter the correct slot" << std::endl;
    }
}

void ServingSystemMenu::getDualConnectivityStatus(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::DcStatus dcStatus = servingSystemMgr->getDcStatus();
        std::cout << "\nENDC Availability: \n"
                  << MyServingSystemHelper::getEndcAvailability(dcStatus.endcAvailability);
        std::cout << "\nDCNR Restriction: \n"
                  << MyServingSystemHelper::getDcnrRestriction(dcStatus.dcnrRestriction);
    }
}

void ServingSystemMenu::requestNetworkInfo(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        auto ret = servingSystemMgr->requestNetworkTime(
            NetworkTimeResponseCallback::networkTimeResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nGet network time request sent successfully\n";
        } else {
            std::cout << "\nGet network time request failed \n";
        }
    }
}

void ServingSystemMenu::requestRFBandInfo(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        auto ret
            = servingSystemMgr->requestRFBandInfo(RFBandInfoResponseCallback::rfBandInfoResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nGet RF band info sent successfully\n";
        } else {
            std::cout << "\nGet RF band info failed \n";
        }
    }
}

void ServingSystemMenu::getNetworkRejectInfo(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::NetworkRejectInfo rejectInfo = {
            {telux::tel::RadioTechnology::RADIO_TECH_UNKNOWN, telux::tel::ServiceDomain::UNKNOWN},
            0, "", ""};
        auto status = servingSystemMgr->getNetworkRejectInfo(rejectInfo);
        if (status == telux::common::Status::SUCCESS) {
            std::cout << "\n getNetworkRejectInfo is successful"
                      << "\n RAT: "
                      << MyServingSystemHelper::getRadioTechnology(rejectInfo.rejectSrvInfo.rat)
                      << "\n Service Domain: "
                      << MyServingSystemHelper::getServiceDomain(rejectInfo.rejectSrvInfo.domain)
                      << "\n Reject cause: " << static_cast<int>(rejectInfo.rejectCause)
                      << "\n MCC: " << rejectInfo.mcc << "\n MNC: " << rejectInfo.mnc << std::endl;
        } else {
            std::cout << "\n getNetworkRejectInfo failed, status: " << static_cast<int>(status);
        }
    }
}

void ServingSystemMenu::getCallBarringInfo(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        std::vector<telux::tel::CallBarringInfo> barringInfo;
        auto status = servingSystemMgr->getCallBarringInfo(barringInfo);
        if (status == telux::common::Status::SUCCESS) {
            std::cout << "\n getCallBarringInfo is successful" << std::endl;
            for (auto info : barringInfo) {
                std::cout
                    << " RAT: " << MyServingSystemHelper::getRadioTechnology(info.rat)
                    << ", Service Domain: " << MyServingSystemHelper::getServiceDomain(info.domain)
                    << ", Call type: " << MyServingSystemHelper::getCallBarringType(info.callType)
                    << std::endl;
            }
        } else {
            std::cout << "\n getCallBarringInfo failed, status: " << static_cast<int>(status);
        }
    }
}

void ServingSystemMenu::getSmsCapability(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::SmsCapability smsCapability
            = {telux::tel::RadioTechnology::RADIO_TECH_UNKNOWN, telux::tel::SmsDomain::UNKNOWN};
        auto status = servingSystemMgr->getSmsCapabilityOverNetwork(smsCapability);
        if (status == telux::common::Status::SUCCESS) {
            std::cout << "\n getSmsCapability is successful"
                      << "\n RAT: " << MyServingSystemHelper::getRadioTechnology(smsCapability.rat)
                      << ((smsCapability.rat != telux::tel::RadioTechnology::RADIO_TECH_NB1_NTN)
                                 ? "\n SMS Domain: "
                                 : "")
                      << ((smsCapability.rat != telux::tel::RadioTechnology::RADIO_TECH_NB1_NTN)
                                 ? MyServingSystemHelper::getSmsDomain(smsCapability.domain)
                                 : "")
                      << ((smsCapability.rat == telux::tel::RadioTechnology::RADIO_TECH_NB1_NTN)
                                 ? "\n SMS Service status: "
                                 : "")
                      << ((smsCapability.rat == telux::tel::RadioTechnology::RADIO_TECH_NB1_NTN)
                                 ? MyServingSystemHelper::getNtnSmsStatus(smsCapability.smsStatus)
                                 : "")
                      << std::endl;
        } else {
            std::cout << "\n getSmsCapability failed, status: " << static_cast<int>(status);
        }
    }
}

void ServingSystemMenu::getLteCsCapability(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::LteCsCapability lteCapability = telux::tel::LteCsCapability::UNKNOWN;
        auto status = servingSystemMgr->getLteCsCapability(lteCapability);
        if (status == telux::common::Status::SUCCESS) {
            std::cout << "\n getLteCsCapability is successful"
                      << "\n LTE CS Capability: "
                      << MyServingSystemHelper::getLteCsCapability(lteCapability) << std::endl;
        } else {
            std::cout << "\n getLteCsCapability failed, status: " << static_cast<int>(status);
        }
    }
}

void ServingSystemMenu::requestRFBandCapability(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        auto ret = servingSystemMgr->requestRFBandCapability(
            RFBandCapabilityResponseCallback::rfBandCapabilityResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nRequest RF band capability sent successfully\n";
        } else {
            std::cout << "\nRequest RF band capability failed \n";
        }
    }
}

void ServingSystemMenu::requestRFBandPref(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        auto ret = servingSystemMgr->requestRFBandPreferences(
            RFBandPrefResponseCallback::rfBandPrefResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nRequest RF band preferences sent successfully\n";
        } else {
            std::cout << "\nRequest RF band preferences failed \n";
        }
    }
}

void ServingSystemMenu::setRFBandPref(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        std::string ratSelection = "";
        char delimiter           = '\n';
        int ratType              = 0;
        std::vector<telux::tel::GsmRFBand> gsmBands;
        std::vector<telux::tel::WcdmaRFBand> wcdmaBands;
        std::vector<telux::tel::LteRFBand> lteBands;
        std::vector<telux::tel::NrRFBand> saBands;
        std::vector<telux::tel::NrRFBand> nsaBands;

        std::cout
            << "Available RATs for RF band preferences: \n"
            << "(1 - GSM\n 2 - WCDMA\n 3 - LTE\n 4 - NR5G_SA\n 5 - NR5G_NSA\n q - exit \n) \n";
        while (true) {
            std::cout << "\nSelect the RAT mode: ";
            std::getline(std::cin, ratSelection, delimiter);
            if (ratSelection.empty()) {
                std::cout << "RAT mode input is empty \n";
                return;
            }
            if (ratSelection == "q") {
                break;
            }
            try {
                ratType = std::stoi(ratSelection);
            } catch (const std::exception &e) {
                std::cout << "ERROR::Invalid input, please enter a numerical value \n";
                return;
            }

            std::string bandSelection = "";
            std::vector<int> options;
            std::stringstream ss(bandSelection);
            int opt = 0;
            int i   = INVALID;
            switch (ratType) {
                case GSM_RAT:
                    std::cout
                        << "Enter GSM RF band preferences for RATs \n"
                        << "(1 - GSM_450\n 2 - GSM_480\n 3 - GSM_750\n 4 - GSM_850\n"
                        << " 5 - GSM_900_EXTENDED\n 6 - GSM_900_PRIMARY\n 7 - GSM_900_RAILWAYS\n"
                        << " 8 - GSM_1800\n 9 - GSM_1900\n"
                        << " For example: enter 1,3 to prefer GSM band 450 & band 750\n) \n";
                    std::getline(std::cin, bandSelection, delimiter);
                    if (bandSelection.empty()) {
                        std::cout << " RF bands selection is empty \n";
                        return;
                    }
                    ss << bandSelection;
                    while (ss >> i) {
                        options.push_back(i);
                        if (ss.peek() == ',' || ss.peek() == ' ')
                            ss.ignore();
                    }
                    for (auto &opt : options) {
                        if (opt >= 1 && opt <= 9) {
                            try {
                                gsmBands.push_back(static_cast<telux::tel::GsmRFBand>(opt));
                            } catch (const std::exception &e) {
                                std::cout << "ERROR: invalid input, please enter numerical values "
                                          << opt << std::endl;
                                return;
                            }
                        } else {
                            std::cout << "Preference of GSM should not be out of range \n";
                            return;
                        }
                    }
                    break;
                case WCDMA_RAT:
                    std::cout
                        << "Enter WCDMA RF band preferences for RATs \n"
                        << "(1 - WCDMA_2100\n 2 - WCDMA_PCS_1900\n 3 - WCDMA_DCS_1800\n"
                        << " 4 - WCDMA_1700_US\n 5 - WCDMA_850\n 6 - WCDMA_800\n 7 - WCDMA_2600\n"
                        << " 8 - WCDMA_900\n 9 - WCDMA_1700_JAPAN\n 10 - WCDMA_1500_JAPAN\n"
                        << " 11 - WCDMA_850_JAPAN\n"
                        << " For example: enter 1,3 to prefer WCDMA band 2100 & band DCS_1800\n) "
                           "\n";
                    std::getline(std::cin, bandSelection, delimiter);
                    if (bandSelection.empty()) {
                        std::cout << " RF bands selection is empty \n";
                        return;
                    }
                    ss << bandSelection;
                    while (ss >> i) {
                        options.push_back(i);
                        if (ss.peek() == ',' || ss.peek() == ' ')
                            ss.ignore();
                    }
                    for (auto &opt : options) {
                        if (opt >= 1 && opt <= 11) {
                            try {
                                wcdmaBands.push_back(static_cast<telux::tel::WcdmaRFBand>(opt));
                            } catch (const std::exception &e) {
                                std::cout << "ERROR: invalid input, please enter numerical values "
                                          << opt << std::endl;
                                return;
                            }
                        } else {
                            std::cout << "Preference of WCDMA should not be out of range \n";
                            return;
                        }
                    }
                    break;
                case LTE_RAT:
                    std::cout << "Enter LTE RF band preferences for RATs \n"
                              << "(For example: enter 1,3 to prefer LTE band 1 & band 3\n) \n";
                    std::getline(std::cin, bandSelection, delimiter);
                    if (bandSelection.empty()) {
                        std::cout << " RF bands selection is empty \n";
                        return;
                    }
                    ss << bandSelection;
                    while (ss >> i) {
                        options.push_back(i);
                        if (ss.peek() == ',' || ss.peek() == ' ')
                            ss.ignore();
                    }
                    for (auto &opt : options) {
                        if (opt >= 1 && opt <= 256) {
                            try {
                                lteBands.push_back(static_cast<telux::tel::LteRFBand>(opt));
                            } catch (const std::exception &e) {
                                std::cout << "ERROR: invalid input, please enter numerical values "
                                          << opt << std::endl;
                                return;
                            }
                        } else {
                            std::cout << "Preference of LTE should not be out of range \n";
                            return;
                        }
                    }
                    break;
                case NR_SA_RAT:
                case NR_NSA_RAT:
                    std::cout << "Enter NR RF band preferences for RATs \n"
                              << "(For example: enter 1,3 to prefer NR band 1 & band 3\n) \n";
                    std::getline(std::cin, bandSelection, delimiter);
                    if (bandSelection.empty()) {
                        std::cout << " RF bands selection is empty \n";
                        return;
                    }
                    ss << bandSelection;
                    while (ss >> i) {
                        options.push_back(i);
                        if (ss.peek() == ',' || ss.peek() == ' ')
                            ss.ignore();
                    }
                    for (auto &opt : options) {
                        if (opt >= 1 && opt <= 261) {
                            try {
                                if (ratType == 4) {
                                    saBands.push_back(static_cast<telux::tel::NrRFBand>(opt));
                                } else {
                                    nsaBands.push_back(static_cast<telux::tel::NrRFBand>(opt));
                                }
                            } catch (const std::exception &e) {
                                std::cout << "ERROR: invalid input, please enter numerical values "
                                          << opt << std::endl;
                                return;
                            }
                        } else {
                            std::cout << "Preference of NR should not be out of range \n";
                            return;
                        }
                    }
                    break;
                default:
                    std::cout << "Invalid configuration selection \n";
                    return;
            }
        }
        auto builder                     = std::make_shared<telux::tel::RFBandListBuilder>();
        telux::common::ErrorCode errCode = telux::common::ErrorCode::UNKNOWN;
        std::shared_ptr<telux::tel::IRFBandList> prefBands
            = builder->addGsmRFBands(gsmBands)
                  .addWcdmaRFBands(wcdmaBands)
                  .addLteRFBands(lteBands)
                  .addNrRFBands(telux::tel::NrType::SA, saBands)
                  .addNrRFBands(telux::tel::NrType::NSA, nsaBands)
                  .build(errCode);
        if (errCode == telux::common::ErrorCode::SUCCESS) {
            auto ret = servingSystemMgr->setRFBandPreferences(
                prefBands, RFBandPrefResponseCallback::setRFBandPrefResponse);
            if (ret == telux::common::Status::SUCCESS) {
                std::cout << "\nSet RF band preferences sent successfully\n";
            } else {
                std::cout << "\nSet RF band preferences failed \n";
            }
        } else {
            std::cout << "\nBuild RF band preferences failed \n";
        }
    }
}

void ServingSystemMenu::getLteConnectedModeRsrpConfig(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::LteConnectedModeConfig config = {};
        auto ret = servingSystemMgr->getLteConnectedModeRsrpConfig(config);
        if (ret == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\n getLteConnectedModeRsrpConfig is successful.\n"
                      << " callType: " << static_cast<int>(config.callType)
                      << ", rsrqThreshold: " << config.rsrqThreshold
                      << ", rsrpOffset: " << config.rsrpOffset << std::endl;
        } else {
            std::cout << "\nGet LTE connected-mode RSRP config failed \n";
        }
    } else {
        std::cout << "ERROR - ServingSystemManger is null \n";
    }
}

void ServingSystemMenu::setLteConnectedModeRsrpConfig(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        std::string tempStr                       = "";
        char delimiter                            = '\n';
        telux::tel::LteConnectedModeConfig config = {};

        std::cout << "Enter RSRP event offset type "
                     "(0-NONE/1-ALL_LTE_CALL/2-VOLTE_CALL): ";
        std::getline(std::cin, tempStr, delimiter);
        try {
            config.callType = static_cast<telux::tel::LteCallType>(std::stoi(tempStr));
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter a numerical value \n";
            return;
        }

        std::cout << "Enter RSRQ threshold (dB): ";
        std::getline(std::cin, tempStr, delimiter);
        try {
            config.rsrqThreshold = std::stoi(tempStr);
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter a numerical value \n";
            return;
        }

        std::cout << "Enter RSRP offset value (dB): ";
        std::getline(std::cin, tempStr, delimiter);
        try {
            config.rsrpOffset = std::stoi(tempStr);
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter a numerical value \n";
            return;
        }

        auto ret = servingSystemMgr->setLteConnectedModeRsrpConfig(config);
        if (ret == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\nSet LTE connected-mode RSRP config is successful\n";
        } else {
            std::cout << "\nSet LTE connected-mode RSRP config failed \n";
        }
    } else {
        std::cout << "ERROR - ServingSystemManger is null \n";
    }
}

void ServingSystemMenu::getLteIdleModeRsrpConfig(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::LteIdleModeConfig config = {};
        auto ret                             = servingSystemMgr->getLteIdleModeRsrpConfig(config);
        if (ret == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\n getLteIdleModeRsrpConfig is successful.\n"
                      << " enabled: " << config.enabled
                      << ", rsrqThreshold: " << static_cast<int>(config.rsrqThreshold)
                      << ", hysteresisDelta: " << static_cast<int>(config.hysteresisDelta)
                      << ", rsrpOffset: " << static_cast<int>(config.rsrpOffset)
                      << ", numSamples: [";
            for (auto &s : config.numSamples) {
                std::cout << static_cast<int>(s) << " ";
            }
            std::cout << "]" << std::endl;
        } else {
            std::cout << "\nGet LTE idle-mode RSRP config failed \n";
        }
    } else {
        std::cout << "ERROR - ServingSystemManger is null \n";
    }
}

void ServingSystemMenu::setLteIdleModeRsrpConfig(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        std::string tempStr                  = "";
        char delimiter                       = '\n';
        telux::tel::LteIdleModeConfig config = {};

        std::cout << "Enable idle-mode RSRP offset optimization? (1-True/0-False): ";
        std::getline(std::cin, tempStr, delimiter);
        try {
            config.enabled = static_cast<bool>(std::stoi(tempStr));
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter a numerical value \n";
            return;
        }

        std::cout << "Enter RSRQ threshold (dB): ";
        std::getline(std::cin, tempStr, delimiter);
        try {
            config.rsrqThreshold = static_cast<int8_t>(std::stoi(tempStr));
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter a numerical value \n";
            return;
        }

        std::cout << "Enter hysteresis delta (dB): ";
        std::getline(std::cin, tempStr, delimiter);
        try {
            config.hysteresisDelta = static_cast<uint8_t>(std::stoi(tempStr));
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter a numerical value \n";
            return;
        }

        std::cout << "Enter RSRP offset (dB): ";
        std::getline(std::cin, tempStr, delimiter);
        try {
            config.rsrpOffset = static_cast<uint8_t>(std::stoi(tempStr));
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter a numerical value \n";
            return;
        }

        std::cout << "Enter " << config.numSamples.size()
                  << " RSRQ filter sample counts, comma-separated (one per DRX cycle length - "
                     "320/640/1280/2560 ms), e.g. 20,10,5,3: ";
        std::getline(std::cin, tempStr, delimiter);
        std::stringstream ss(tempStr);
        int value  = 0;
        size_t idx = 0;
        while (ss >> value && idx < config.numSamples.size()) {
            config.numSamples[idx++] = static_cast<uint8_t>(value);
            if (ss.peek() == ',' || ss.peek() == ' ') {
                ss.ignore();
            }
        }
        if (idx != config.numSamples.size()) {
            std::cout << "ERROR::Expected " << config.numSamples.size() << " sample counts \n";
            return;
        }

        auto ret = servingSystemMgr->setLteIdleModeRsrpConfig(config);
        if (ret == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\nSet LTE idle-mode RSRP config is successful\n";
        } else {
            std::cout << "\nSet LTE idle-mode RSRP config failed \n";
        }
    } else {
        std::cout << "ERROR - ServingSystemManger is null \n";
    }
}

void ServingSystemMenu::requestLteSib16NetworkTimeInfo(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        auto ret = servingSystemMgr->requestLteSib16NetworkTime(
            NetworkTimeResponseCallback::networkTimeResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nGet LTE SIB16 network time request sent successfully\n";
        } else {
            std::cout << "\nGet LTE SIB16 network time request failed \n";
        }
    } else {
        std::cout << "\nGet LTE SIB16 network time request failed \n";
    }
}

void ServingSystemMenu::requestNr5gRrcUtcTimeInfo(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        auto ret = servingSystemMgr->requestNr5gRrcUtcTime(
            NetworkTimeResponseCallback::networkTimeResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nGet NR5G RRC UTC time request sent successfully\n";
        } else {
            std::cout << "\nGet NR5G RRC UTC time request failed \n";
        }
    } else {
        std::cout << "\nGet NR5G RRC UTC time request failed \n";
    }
}

void ServingSystemMenu::getHplmnSearchTime(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        uint32_t time = 0;
        auto error    = servingSystemMgr->getHplmnSearchTime(time);
        if (error == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\n getHplmnSearchTime is successful \n time : " << time << std::endl;
        } else {
            std::cout << "\n getHplmnSearchTime failed, error: " << static_cast<int>(error);
        }
    } else {
        std::cout << "ERROR - ServingSystemManger is null \n";
    }
}

void ServingSystemMenu::setHplmnSearchTime(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        std::string timeSelection = "";
        char delimiter            = '\n';
        uint32_t time             = 0;

        std::cout << "Enter HPLMN search time(in minutes) :";
        std::getline(std::cin, timeSelection, delimiter);
        if (timeSelection.empty()) {
            std::cout << " HPLMN search time is empty \n";
            return;
        }
        try {
            time = std::stoul(timeSelection);
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter a numerical value \n";
            return;
        }
        auto error = servingSystemMgr->setHplmnSearchTime(time);
        if (error == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\n setHplmnSearchTime is successful \n" << std::endl;
        } else {
            std::cout << "\n setHplmnSearchTime failed, error: " << static_cast<int>(error);
        }
    } else {
        std::cout << "ERROR - ServingSystemManger is null \n";
    }
}

void ServingSystemMenu::requestRrcState(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        auto ret = servingSystemMgr->requestRrcState(RrcStateResponseCallback::rrcStateResponse);
        if (ret == telux::common::Status::SUCCESS) {
            std::cout << "\nGet RRC state request sent successfully\n";
        } else {
            std::cout << "\nGet RRC state request failed, status: " << static_cast<int>(ret);
        }
    } else {
        std::cout << "\nGet RRC state failed due to ServingSystem manager instance is null\n";
    }
}

void ServingSystemMenu::registerListener(std::vector<std::string> inputCommand) {
    std::cout << " register serving system listener " << std::endl;
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (!servingSystemMgr) {
        std::cout << "ERROR - ServingSystemManager is null\n";
        return;
    }
    std::string maskSelection = "";
    char delimiter            = '\n';
    std::cout << "Enter notification type bits to register, comma-separated:\n"
                 " 0=SYSTEM_INFO\n"
                 " 1=RF_BAND_INFO\n"
                 " 2=NETWORK_REJ_INFO\n"
                 " 3=LTE_SIB16_NETWORK_TIME\n"
                 " 4=NR5G_RRC_UTC_TIME\n"
                 " 5=ARFCN_INFO\n"
                 "Enter selection, or leave blank to register all notifications: ";
    std::getline(std::cin, maskSelection, delimiter);
    telux::tel::ServingSystemNotificationMask mask;
    if (maskSelection.empty()) {
        mask = telux::tel::IServingSystemManager::ALL_NOTIFICATIONS;
        std::cout << " No selection made, registering all notifications\n";
    } else {
        std::stringstream ss(maskSelection);
        std::string token;
        try {
            while (std::getline(ss, token, ',')) {
                int bit = std::stoi(token);
                if (bit >= static_cast<int>(telux::tel::ServingSystemNotificationType::SYSTEM_INFO)
                    && bit <= static_cast<int>(
                           telux::tel::ServingSystemNotificationType::ARFCN_INFO)) {
                    mask.set(bit);
                } else {
                    std::cout << "WARNING: bit value " << bit << " is out of range, ignoring.\n";
                }
            }
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter numerical values \n";
            return;
        }
    }
    auto status = servingSystemMgr->registerListener(servingSystemListener_, mask);
    if (status == telux::common::Status::SUCCESS) {
        std::cout << "Successfully registered listener with mask: " << mask.to_string() << "\n";
    } else if (status == telux::common::Status::ALREADY) {
        std::cout << "Already registered listener with mask: " << mask.to_string() << "\n";
    } else {
        std::cout << "Failed to registerListener for Serving system Manager\n";
    }
}

void ServingSystemMenu::deregisterListener(std::vector<std::string> inputCommand) {
    std::cout << " deregister serving system listener " << std::endl;
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (!servingSystemMgr) {
        std::cout << "ERROR - ServingSystemManager is null\n";
        return;
    }
    std::string maskSelection = "";
    char delimiter            = '\n';
    std::cout << "Enter notification type bits to deregister, comma-separated:\n"
                 " 0=SYSTEM_INFO\n"
                 " 1=RF_BAND_INFO\n"
                 " 2=NETWORK_REJ_INFO\n"
                 " 3=LTE_SIB16_NETWORK_TIME\n"
                 " 4=NR5G_RRC_UTC_TIME\n"
                 " 5=ARFCN_INFO\n"
                 "Enter selection, or leave blank to deregister all notifications: ";
    std::getline(std::cin, maskSelection, delimiter);
    telux::tel::ServingSystemNotificationMask mask;
    if (maskSelection.empty()) {
        mask = telux::tel::IServingSystemManager::ALL_NOTIFICATIONS;
        std::cout << " No selection made, deregistering all notifications\n";
    } else {
        std::stringstream ss(maskSelection);
        std::string token;
        try {
            while (std::getline(ss, token, ',')) {
                int bit = std::stoi(token);
                if (bit >= static_cast<int>(telux::tel::ServingSystemNotificationType::SYSTEM_INFO)
                    && bit <= static_cast<int>(
                           telux::tel::ServingSystemNotificationType::ARFCN_INFO)) {
                    mask.set(bit);
                } else {
                    std::cout << "WARNING: bit value " << bit << " is out of range, ignoring.\n";
                }
            }
        } catch (const std::exception &e) {
            std::cout << "ERROR::Invalid input, please enter numerical values \n";
            return;
        }
    }
    auto status = servingSystemMgr->deregisterListener(servingSystemListener_, mask);
    if (status == telux::common::Status::SUCCESS) {
        std::cout << "Successfully deregistered listener with mask: " << mask.to_string() << "\n";
    } else if (status == telux::common::Status::NOSUCH) {
        std::cout << "Listener already deregistered with mask: " << mask.to_string() << "\n";
    } else {
        std::cout << "Failed to deregisterListener for Serving system Manager\n";
    }
}

void ServingSystemMenu::setSystemInfoNotificationFilter(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        std::string filterSelection = "";
        char delimiter              = '\n';

        std::cout << "Enter filter bits to enable, comma-separated:\n"
                     " 0=SRV_STATUS\n"
                     " 1=SRV_DOMAIN\n"
                     " 2=CS_BAR_STATUS\n"
                     " 3=PS_BAR_STATUS\n"
                     " 4=LTE_SMS_STATUS\n"
                     " 5=SRV_STATUS_TOGGLE\n"
                     "Enter selection, or leave blank to reset/clear the filter"
                     " (reports all system information changes): ";
        std::getline(std::cin, filterSelection, delimiter);

        telux::tel::SystemInfoNotificationFilterMask mask;
        if (filterSelection.empty()) {
            std::cout << " Filter selection is empty, resetting filter \n";
        } else {
            std::stringstream ss(filterSelection);
            std::string token;
            try {
                while (std::getline(ss, token, ',')) {
                    int bit = std::stoi(token);
                    if (bit >= telux::tel::SystemInfoNotificationFilter::SRV_STATUS
                        && bit <= telux::tel::SystemInfoNotificationFilter::SRV_STATUS_TOGGLE) {
                        mask.set(bit);
                    } else {
                        std::cout << "WARNING: bit value " << bit
                                  << " is out of range, ignoring.\n";
                    }
                }
            } catch (const std::exception &e) {
                std::cout << "ERROR::Invalid input, please enter numerical values \n";
                return;
            }
        }

        auto error = servingSystemMgr->setSystemInfoNotificationFilter(mask);
        if (error == telux::common::ErrorCode::SUCCESS) {
            std::cout << "\n setSystemInfoNotificationFilter is successful \n" << std::endl;
        } else {
            std::cout
                << "\n setSystemInfoNotificationFilter failed, error: " << static_cast<int>(error)
                << std::endl;
        }
    } else {
        std::cout << "ERROR - ServingSystemManger is null \n";
    }
}

void ServingSystemMenu::getSystemInfoNotificationFilter(std::vector<std::string> userInput) {
    auto servingSystemMgr = servingSystemMgrs_[slot_ - 1];
    if (servingSystemMgr) {
        telux::tel::SystemInfoNotificationFilterMask mask;
        auto error = servingSystemMgr->getSystemInfoNotificationFilter(mask);
        if (error == telux::common::ErrorCode::SUCCESS) {
            std::cout
                << "\n getSystemInfoNotificationFilter is successful, mask: " << mask.to_string()
                << std::endl;
            std::cout << " SRV_STATUS: "
                      << mask.test(telux::tel::SystemInfoNotificationFilter::SRV_STATUS)
                      << "\n SRV_DOMAIN: "
                      << mask.test(telux::tel::SystemInfoNotificationFilter::SRV_DOMAIN)
                      << "\n CS_BAR_STATUS: "
                      << mask.test(telux::tel::SystemInfoNotificationFilter::CS_BAR_STATUS)
                      << "\n PS_BAR_STATUS: "
                      << mask.test(telux::tel::SystemInfoNotificationFilter::PS_BAR_STATUS)
                      << "\n LTE_SMS_STATUS: "
                      << mask.test(telux::tel::SystemInfoNotificationFilter::LTE_SMS_STATUS)
                      << "\n SRV_STATUS_TOGGLE: "
                      << mask.test(telux::tel::SystemInfoNotificationFilter::SRV_STATUS_TOGGLE)
                      << std::endl;
        } else {
            std::cout
                << "\n getSystemInfoNotificationFilter failed, error: " << static_cast<int>(error)
                << std::endl;
        }
    } else {
        std::cout << "ERROR - ServingSystemManger is null \n";
    }
}
