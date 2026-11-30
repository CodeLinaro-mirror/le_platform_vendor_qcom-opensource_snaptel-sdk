/*
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include <map>
#include "telux/tel/SignalStrength.hpp"
#include "common/Logger.hpp"

// Constants used for Signal Strength
#define SIGNAL_STRENGTH_UNKNOWN 99
#define SIGNAL_STRENGTH_DEFAULT -1
// GSM constants
#define MAX_GSM_LEVEL 31
#define MIN_GSM_LEVEL 0
#define GSM_DBM_CONVERSION_FACTOR -113
#define GSM_DBM_MULTIPLICATION_FACTOR 2
#define MIN_GSM_RSSI -100
#define MAX_GSM_RSSI -25

// LTE constants
#define MAX_LTE_RSSNR_LEVEL 300
#define MIN_LTE_RSSNR_LEVEL -200
#define MIN_LTE_ASU_SIGNAL_STRENGTH 0
#define MAX_LTE_ASU_SIGNAL_STRENGTH 97
#define MAX_LTE_SIGNAL_STRENGTH 31
#define MIN_LTE_SIGNAL_STRENGTH 0
#define LTE_SIGNAL_STRENGTH_CONVERSION_FACTOR 140
#define LTE_RSSI_DBM_CONVERSION_FACTOR -113
#define LTE_RSSI_DBM_MULTIPLICATION_FACTOR 2
#define MIN_LTE_RSRP -140
#define MAX_LTE_RSRP -43
#define MIN_LTE_RSRQ -34
#define MAX_LTE_RSRQ 3
#define MIN_LTE_RSSI -100
#define MAX_LTE_RSSI -25

// wcdma constants
#define MAX_WCDMA_LEVEL 31
#define MIN_WCDMA_LEVEL 0
#define MIN_WCDMA_ECIO -20
#define MAX_WCDMA_ECIO 0
#define WCDMA_SIGNAL_STRENGTH_CONVERSION_FACTOR 120
#define MIN_WCDMA_RSCP -120
#define MAX_WCDMA_RSCP -24
#define WCDMA_DBM_CONVERSION_FACTOR -113
#define WCDMA_DBM_MULTIPLICATION_FACTOR 2
#define MIN_WCDMA_RSSI -100
#define MAX_WCDMA_RSSI -25

// NR5G constants
#define MIN_NR5G_SIGNAL_STRENGTH 0
#define MAX_NR5G_SIGNAL_STRENGTH 97
#define NR5G_SIGNAL_STRENGTH_CONVERSION_FACTOR 140
#define MIN_NR5G_RSRP -156
#define MAX_NR5G_RSRP -31
#define MIN_NR5G_RSRP_FOR_ASU_LEVEL -140
#define MAX_NR5G_RSRP_FOR_ASU_LEVEL -43
#define MIN_NR5G_RSRQ -43
#define MAX_NR5G_RSRQ 20
#define MIN_NR5G_RSSNR_LEVEL -230
#define MAX_NR5G_RSSNR_LEVEL 400

// NB1 NTN constants
#define MAX_NB1_NTN_RSSNR_LEVEL 300
#define MIN_NB1_NTN_RSSNR_LEVEL -200
#define MIN_NB1_NTN_SIGNAL_STRENGTH 0
#define MAX_NB1_NTN_SIGNAL_STRENGTH 31
#define NB1_NTN_RSSI_DBM_CONVERSION_FACTOR -113
#define NB1_NTN_RSSI_DBM_MULTIPLICATION_FACTOR 2
#define MIN_NB1_NTN_RSRP -140
#define MAX_NB1_NTN_RSRP -44
#define MIN_NB1_NTN_RSRQ -20
#define MAX_NB1_NTN_RSRQ -3
#define MIN_NB1_NTN_RSSI -100
#define MAX_NB1_NTN_RSSI -25

// NR5G NTN constants (QMI units)
#define MIN_NR5G_NTN_RSRP -140
#define MAX_NR5G_NTN_RSRP -44
#define MIN_NR5G_NTN_RSRQ -43
#define MAX_NR5G_NTN_RSRQ 20
#define MIN_NR5G_NTN_RSSNR -230
#define MAX_NR5G_NTN_RSSNR 400

namespace telux {

namespace tel {

// Signal strength level map for gsm, lte and cdma, if value is greater than specified range
// return the signal level
// clang-format off
std::map<SignalStrengthLevel, int> gsmLevelMap {
   {SignalStrengthLevel::LEVEL_1, 0},
   {SignalStrengthLevel::LEVEL_2, 3},
   {SignalStrengthLevel::LEVEL_3, 5},
   {SignalStrengthLevel::LEVEL_4, 8},
   {SignalStrengthLevel::LEVEL_5, 12},
};

std::map<SignalStrengthLevel, int> lteRsrpLevelMap {
   {SignalStrengthLevel::LEVEL_1, -140},
   {SignalStrengthLevel::LEVEL_2, -100},
   {SignalStrengthLevel::LEVEL_3, -90},
   {SignalStrengthLevel::LEVEL_4, -80},
   {SignalStrengthLevel::LEVEL_5, -70},
};

std::map<SignalStrengthLevel, int> lteRssnrLevelMap {
   {SignalStrengthLevel::LEVEL_1, -200},
   {SignalStrengthLevel::LEVEL_2, -30},
   {SignalStrengthLevel::LEVEL_3, 10},
   {SignalStrengthLevel::LEVEL_4, 45},
   {SignalStrengthLevel::LEVEL_5, 130},
};

std::map<SignalStrengthLevel, int> lteLevelMap {
   {SignalStrengthLevel::LEVEL_1, 0},
   {SignalStrengthLevel::LEVEL_2, 5},
   {SignalStrengthLevel::LEVEL_3, 7},
   {SignalStrengthLevel::LEVEL_4, 9},
   {SignalStrengthLevel::LEVEL_5, 12},
};

std::map<SignalStrengthLevel, int> wcdmaRscpLevelMap {
   {SignalStrengthLevel::LEVEL_1, -120},
   {SignalStrengthLevel::LEVEL_2, -115},
   {SignalStrengthLevel::LEVEL_3, -105},
   {SignalStrengthLevel::LEVEL_4, -95},
   {SignalStrengthLevel::LEVEL_5, -85},
};

std::map<SignalStrengthLevel, int> nr5gRsrpLevelMap {
   {SignalStrengthLevel::LEVEL_1, -140},
   {SignalStrengthLevel::LEVEL_2, -110},
   {SignalStrengthLevel::LEVEL_3, -90},
   {SignalStrengthLevel::LEVEL_4, -80},
   {SignalStrengthLevel::LEVEL_5, -65},
};

std::map<SignalStrengthLevel, int> nr5gRssnrLevelMap {
   {SignalStrengthLevel::LEVEL_1, -230},
   {SignalStrengthLevel::LEVEL_2, -50},
   {SignalStrengthLevel::LEVEL_3, 50},
   {SignalStrengthLevel::LEVEL_4, 150},
   {SignalStrengthLevel::LEVEL_5, 300},
};

std::map<SignalStrengthLevel, int> nr5gNtnRsrpLevelMap {
   {SignalStrengthLevel::LEVEL_1, -140},
   {SignalStrengthLevel::LEVEL_2, -115},
   {SignalStrengthLevel::LEVEL_3, -90},
   {SignalStrengthLevel::LEVEL_4, -80},
   {SignalStrengthLevel::LEVEL_5, -65},
};

std::map<SignalStrengthLevel, int> nr5gNtnRssnrLevelMap {
   {SignalStrengthLevel::LEVEL_1, -230},
   {SignalStrengthLevel::LEVEL_2, -50},
   {SignalStrengthLevel::LEVEL_3, 50},
   {SignalStrengthLevel::LEVEL_4, 150},
   {SignalStrengthLevel::LEVEL_5, 300},
};

std::map<SignalStrengthLevel, int> nb1NtnRsrpLevelMap {
   {SignalStrengthLevel::LEVEL_1, -140},
   {SignalStrengthLevel::LEVEL_2, -100},
   {SignalStrengthLevel::LEVEL_3, -90},
   {SignalStrengthLevel::LEVEL_4, -80},
   {SignalStrengthLevel::LEVEL_5, -70},
};

std::map<SignalStrengthLevel, int> nb1NtnRssnrLevelMap {
   {SignalStrengthLevel::LEVEL_1, -200},
   {SignalStrengthLevel::LEVEL_2, -30},
   {SignalStrengthLevel::LEVEL_3, 10},
   {SignalStrengthLevel::LEVEL_4, 45},
   {SignalStrengthLevel::LEVEL_5, 130},
};

std::map<SignalStrengthLevel, int> nb1NtnLevelMap {
   {SignalStrengthLevel::LEVEL_1, 0},
   {SignalStrengthLevel::LEVEL_2, 5},
   {SignalStrengthLevel::LEVEL_3, 7},
   {SignalStrengthLevel::LEVEL_4, 9},
   {SignalStrengthLevel::LEVEL_5, 12},
};

// clang-format on

inline SignalStrengthLevel calculateLevel(int val, std::map<SignalStrengthLevel, int> levelMap) {
    SignalStrengthLevel level = SignalStrengthLevel::LEVEL_UNKNOWN;
    for (auto &it : levelMap) {
        if (val >= it.second) {
            level = it.first;
        } else {
            break;
        }
    }
    return level;
};

inline int inRange(int value, int min, int max) {
    if (value < min || value > max) {
        return INVALID_SIGNAL_STRENGTH_VALUE;
    }
    return value;
}

SignalStrength::SignalStrength(std::shared_ptr<LteSignalStrengthInfo> lteSignalStrengthInfo,
    std::shared_ptr<GsmSignalStrengthInfo> gsmSignalStrengthInfo,
    std::shared_ptr<WcdmaSignalStrengthInfo> wcdmaSignalStrengthInfo,
    std::shared_ptr<Nr5gSignalStrengthInfo> nr5gSignalStrengthInfo,
    std::shared_ptr<Nb1NtnSignalStrengthInfo> nb1NtnSignalStrengthInfo,
    std::shared_ptr<Nr5gNtnSignalStrengthInfo> nr5gNtnSignalStrengthInfo)
   : lteSS_(lteSignalStrengthInfo)
   , gsmSS_(gsmSignalStrengthInfo)
   , wcdmaSS_(wcdmaSignalStrengthInfo)
   , nr5gSS_(nr5gSignalStrengthInfo)
   , nb1NtnSS_(nb1NtnSignalStrengthInfo)
   , nr5gNtnSS_(nr5gNtnSignalStrengthInfo) {
    LOG(DEBUG, "Signal Strength Constructor");
}

std::shared_ptr<LteSignalStrengthInfo> SignalStrength::getLteSignalStrength() {
    return lteSS_;
}

std::shared_ptr<GsmSignalStrengthInfo> SignalStrength::getGsmSignalStrength() {
    return gsmSS_;
}

std::shared_ptr<WcdmaSignalStrengthInfo> SignalStrength::getWcdmaSignalStrength() {
    return wcdmaSS_;
}

std::shared_ptr<Nr5gSignalStrengthInfo> SignalStrength::getNr5gSignalStrength() {
    return nr5gSS_;
}

std::shared_ptr<Nb1NtnSignalStrengthInfo> SignalStrength::getNb1NtnSignalStrength() {
    return nb1NtnSS_;
}

std::shared_ptr<Nr5gNtnSignalStrengthInfo> SignalStrength::getNr5gNtnSignalStrength() {
    return nr5gNtnSS_;
}

Nr5gNtnSignalStrengthInfo::Nr5gNtnSignalStrengthInfo(int rsrp, int rsrq, int rssnr) {
    LOG(DEBUG, __FUNCTION__, " Before range check, RSRP: ", rsrp, " RSRQ: ", rsrq,
        " RSSNR: ", rssnr);
    rsrp_           = inRange(rsrp, MIN_NR5G_NTN_RSRP, MAX_NR5G_NTN_RSRP);
    signalStrength_ = rsrp_ == INVALID_SIGNAL_STRENGTH_VALUE ? INVALID_SIGNAL_STRENGTH_VALUE
                                                             : rsrp_ - MIN_NR5G_NTN_RSRP;
    rsrq_           = inRange(rsrq, MIN_NR5G_NTN_RSRQ, MAX_NR5G_NTN_RSRQ);
    rssnr_          = inRange(rssnr, MIN_NR5G_NTN_RSSNR, MAX_NR5G_NTN_RSSNR);
    rssi_           = INVALID_SIGNAL_STRENGTH_VALUE;
    LOG(DEBUG, __FUNCTION__, " After range check, RSRP: ", rsrp_, " RSRQ: ", rsrq_,
        " RSSNR: ", rssnr_);
}
const SignalStrengthLevel Nr5gNtnSignalStrengthInfo::getLevel() const {
    SignalStrengthLevel rsrpLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((rsrp_ >= MIN_NR5G_NTN_RSRP) && (rsrp_ <= MAX_NR5G_NTN_RSRP)) {
        rsrpLevel = calculateLevel(rsrp_, nr5gNtnRsrpLevelMap);
    }

    SignalStrengthLevel rssnrLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((rssnr_ >= MIN_NR5G_NTN_RSSNR) && (rssnr_ <= MAX_NR5G_NTN_RSSNR)) {
        rssnrLevel = calculateLevel(rssnr_, nr5gNtnRssnrLevelMap);
    }

    // Use the strongest valid RSRP or RSSNR level, consistent with standard NR5G.
    if (rsrpLevel != SignalStrengthLevel::LEVEL_UNKNOWN
        && rssnrLevel != SignalStrengthLevel::LEVEL_UNKNOWN) {
        return (rsrpLevel > rssnrLevel) ? rsrpLevel : rssnrLevel;
    }

    if (rssnrLevel != SignalStrengthLevel::LEVEL_UNKNOWN)
        return rssnrLevel;

    if (rsrpLevel != SignalStrengthLevel::LEVEL_UNKNOWN)
        return rsrpLevel;

    return SignalStrengthLevel::LEVEL_UNKNOWN;
}
const int Nr5gNtnSignalStrengthInfo::getDbm() const {
    return rsrp_;
}
const int Nr5gNtnSignalStrengthInfo::getRsrq() const {
    return rsrq_;
}
const int Nr5gNtnSignalStrengthInfo::getRssnr() const {
    return rssnr_;
}

const int Nr5gNtnSignalStrengthInfo::getNr5gNtnSignalStrength() const {
    return signalStrength_;
}

LteSignalStrengthInfo::LteSignalStrengthInfo(
    int lteSignalStrength, int lteRsrp, int lteRsrq, int lteRssnr, int lteRssi) {

    LOG(DEBUG, __FUNCTION__, " Before range check, Signal Strength: ", lteSignalStrength,
        " RSRP: ", lteRsrp, " RSRQ: ", lteRsrq, " RSSNR: ", lteRssnr, " RSSI: ", lteRssi);

    lteSignalStrength_
        = inRange(lteSignalStrength, MIN_LTE_SIGNAL_STRENGTH, MAX_LTE_SIGNAL_STRENGTH);
    lteRssi_ = inRange(lteRssi, MIN_LTE_RSSI, MAX_LTE_RSSI);
    lteRsrp_ = inRange(lteRsrp, MIN_LTE_RSRP, MAX_LTE_RSRP);
    if (lteRsrp == INVALID_SIGNAL_STRENGTH_VALUE) {
        lteAsu_ = INVALID_SIGNAL_STRENGTH_VALUE;
    } else if (lteRsrp <= MIN_LTE_RSRP) {
        lteAsu_ = MIN_LTE_ASU_SIGNAL_STRENGTH;
    } else if (lteRsrp >= MAX_LTE_RSRP) {
        lteAsu_ = MAX_LTE_ASU_SIGNAL_STRENGTH;
    } else {
        lteAsu_ = lteRsrp + LTE_SIGNAL_STRENGTH_CONVERSION_FACTOR;
    }
    lteRsrq_  = inRange(lteRsrq, MIN_LTE_RSRQ, MAX_LTE_RSRQ);
    lteRssnr_ = inRange(lteRssnr, MIN_LTE_RSSNR_LEVEL, MAX_LTE_RSSNR_LEVEL);
    LOG(DEBUG, __FUNCTION__, " After range check, Signal Strength: ", lteSignalStrength_,
        " RSRP: ", lteRsrp_, " RSRQ: ", lteRsrq_, " RSSNR: ", lteRssnr_, " RSSI: ", lteRssi_);
}

const int LteSignalStrengthInfo::getLteSignalStrength() const {
    return lteAsu_;
}

const int LteSignalStrengthInfo::getLteReferenceSignalReceiveQuality() const {
    return lteRsrq_;
}

const int LteSignalStrengthInfo::getLteReferenceSignalSnr() const {
    return lteRssnr_;
}

const int LteSignalStrengthInfo::getDbm() const {
    return lteRsrp_;
}

const int LteSignalStrengthInfo::getRssi() const {
    return lteRssi_;
}

const SignalStrengthLevel LteSignalStrengthInfo::getLevel() const {

    SignalStrengthLevel rsrpLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((lteRsrp_ >= MIN_LTE_RSRP) && (lteRsrp_ <= MAX_LTE_RSRP)) {
        rsrpLevel = calculateLevel(lteRsrp_, lteRsrpLevelMap);
    }

    SignalStrengthLevel rsnrLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((lteRssnr_ >= MIN_LTE_RSSNR_LEVEL) && (lteRssnr_ <= MAX_LTE_RSSNR_LEVEL)) {
        rsnrLevel = calculateLevel(lteRssnr_, lteRssnrLevelMap);
    }

    SignalStrengthLevel sigStrengthLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((lteSignalStrength_ >= MIN_LTE_RSSI) && (lteSignalStrength_ <= MAX_LTE_RSSI)) {
        sigStrengthLevel = calculateLevel(lteSignalStrength_, lteLevelMap);
    }

    // Give preference to rsrpLevel
    if (rsrpLevel != SignalStrengthLevel::LEVEL_UNKNOWN
        && rsnrLevel != SignalStrengthLevel::LEVEL_UNKNOWN) {
        return (rsrpLevel > rsnrLevel ? rsrpLevel : rsnrLevel);
    }

    if (rsnrLevel != SignalStrengthLevel::LEVEL_UNKNOWN)
        return rsnrLevel;

    if (rsrpLevel != SignalStrengthLevel::LEVEL_UNKNOWN)
        return rsrpLevel;

    // if we don't have valid rsrp and rsnr values use signal strength level
    return sigStrengthLevel;
}

GsmSignalStrengthInfo::GsmSignalStrengthInfo(int gsmSignalStrength, int gsmRssi) {

    LOG(DEBUG, __FUNCTION__, " Before range check, Signal Strength: ", gsmSignalStrength,
        " RSSI: ", gsmRssi);
    gsmSignalStrength_ = inRange(gsmSignalStrength, MIN_GSM_LEVEL, MAX_GSM_LEVEL);
    rssi_              = inRange(gsmRssi, MIN_GSM_RSSI, MAX_GSM_RSSI);
    LOG(DEBUG, __FUNCTION__, " After range check, Signal Strength: ", gsmSignalStrength_,
        " RSSI: ", rssi_);
}

const int GsmSignalStrengthInfo::getGsmSignalStrength() const {
    return gsmSignalStrength_;
}

const int GsmSignalStrengthInfo::getDbm() const {
    LOG(DEBUG, __FUNCTION__, " dBm = ", rssi_);
    return rssi_;
}

const int GsmSignalStrengthInfo::getRssi() const {
    return rssi_;
}

const SignalStrengthLevel GsmSignalStrengthInfo::getLevel() const {
    // Valid values are 0-31, 99 as defined in TS 27.007 8.5
    if (gsmSignalStrength_ >= MIN_GSM_LEVEL && gsmSignalStrength_ <= MAX_GSM_LEVEL) {
        return calculateLevel(gsmSignalStrength_, gsmLevelMap);
    }
    return SignalStrengthLevel::LEVEL_UNKNOWN;
}

WcdmaSignalStrengthInfo::WcdmaSignalStrengthInfo(int signalStrength, int ecio, int rscp, int rssi) {
    LOG(DEBUG, __FUNCTION__, " Before range check, Signal Strength: ", signalStrength,
        " ECIO: ", ecio, " RSCP: ", rscp, " RSSI: ", rssi);
    signalStrength_ = inRange(signalStrength, MIN_WCDMA_LEVEL, MAX_WCDMA_LEVEL);
    rssi_           = inRange(rssi, MIN_WCDMA_RSSI, MAX_WCDMA_RSSI);
    ecio_           = inRange(ecio, MIN_WCDMA_ECIO, MAX_WCDMA_ECIO);
    rscp_           = inRange(rscp, MIN_WCDMA_RSCP, MAX_WCDMA_RSCP);
    signalStrength_ = rscp_;
    LOG(DEBUG, __FUNCTION__, " After range check, Signal Strength: ", signalStrength_,
        " ECIO: ", ecio_, " RSCP: ", rscp_, " RSSI: ", rssi_);
}

const SignalStrengthLevel WcdmaSignalStrengthInfo::getLevel() const {
    // Valid values are [-120, -24] as defined in TS 27.007 8.5
    if (rscp_ != INVALID_SIGNAL_STRENGTH_VALUE) {
        return calculateLevel(rscp_, wcdmaRscpLevelMap);
    }
    return SignalStrengthLevel::LEVEL_UNKNOWN;
}

const int WcdmaSignalStrengthInfo::getDbm() const {
    if (rscp_ != INVALID_SIGNAL_STRENGTH_VALUE) {
        LOG(DEBUG, __FUNCTION__, " dBm = ", rscp_);
        return rscp_;
    }
    LOG(DEBUG, __FUNCTION__, " dBm = ", rssi_);
    return rssi_;
}

const int WcdmaSignalStrengthInfo::getRssi() const {
    return rssi_;
}

const int WcdmaSignalStrengthInfo::getSignalStrength() const {
    // Valid values are [0, 96] as defined in TS 27.007 8.5
    LOG(DEBUG, __FUNCTION__);
    if (rscp_ != INVALID_SIGNAL_STRENGTH_VALUE) {
        return rscp_ + WCDMA_SIGNAL_STRENGTH_CONVERSION_FACTOR;
    }
    return INVALID_SIGNAL_STRENGTH_VALUE;
}

const int WcdmaSignalStrengthInfo::getEcio() const {
    LOG(DEBUG, __FUNCTION__, " ECIO: ", ecio_);
    return ecio_;
}

const int WcdmaSignalStrengthInfo::getRscp() const {
    LOG(DEBUG, __FUNCTION__, " RSCP: ", rscp_);
    return rscp_;
}

Nr5gSignalStrengthInfo::Nr5gSignalStrengthInfo(int rsrp, int rsrq, int rssnr) {
    LOG(DEBUG, __FUNCTION__, " Before range check, RSRP: ", rsrp, " RSRQ: ", rsrq,
        " RSSNR: ", rssnr);
    rsrp_ = inRange(rsrp, MIN_NR5G_RSRP, MAX_NR5G_RSRP);
    if (rsrp == INVALID_SIGNAL_STRENGTH_VALUE) {
        nr5gAsu_ = INVALID_SIGNAL_STRENGTH_VALUE;
    } else if (rsrp <= MIN_NR5G_RSRP_FOR_ASU_LEVEL) {
        nr5gAsu_ = MIN_NR5G_SIGNAL_STRENGTH;
    } else if (rsrp >= MAX_NR5G_RSRP_FOR_ASU_LEVEL) {
        nr5gAsu_ = MAX_NR5G_SIGNAL_STRENGTH;
    } else {
        nr5gAsu_ = rsrp + NR5G_SIGNAL_STRENGTH_CONVERSION_FACTOR;
    }
    rsrq_  = inRange(rsrq, MIN_NR5G_RSRQ, MAX_NR5G_RSRQ);
    rssnr_ = inRange(rssnr, MIN_NR5G_RSSNR_LEVEL, MAX_NR5G_RSSNR_LEVEL);
    LOG(DEBUG, __FUNCTION__, " After range check, RSRP: ", rsrp_, " RSRQ: ", rsrq_,
        " RSSNR: ", rssnr_, " ASU: ", nr5gAsu_);
}

const int Nr5gSignalStrengthInfo::getNr5gSignalStrength() const {
    return nr5gAsu_;
}

const int Nr5gSignalStrengthInfo::getDbm() const {
    return rsrp_;
}

const int Nr5gSignalStrengthInfo::getReferenceSignalReceiveQuality() const {
    return rsrq_;
}

const int Nr5gSignalStrengthInfo::getReferenceSignalSnr() const {
    return rssnr_;
}

const SignalStrengthLevel Nr5gSignalStrengthInfo::getLevel() const {

    SignalStrengthLevel rsrpLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((rsrp_ >= MIN_NR5G_RSRP) && (rsrp_ <= MAX_NR5G_RSRP)) {
        rsrpLevel = calculateLevel(rsrp_, nr5gRsrpLevelMap);
    }

    SignalStrengthLevel rssnrLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((rssnr_ >= MIN_NR5G_RSSNR_LEVEL) && (rssnr_ <= MAX_NR5G_RSSNR_LEVEL)) {
        rssnrLevel = calculateLevel(rssnr_, nr5gRssnrLevelMap);
    }

    // Give preference to rsrpLevel
    if (rsrpLevel != SignalStrengthLevel::LEVEL_UNKNOWN
        && rssnrLevel != SignalStrengthLevel::LEVEL_UNKNOWN) {
        return (rsrpLevel > rssnrLevel ? rsrpLevel : rssnrLevel);
    }

    if (rssnrLevel != SignalStrengthLevel::LEVEL_UNKNOWN)
        return rssnrLevel;

    if (rsrpLevel != SignalStrengthLevel::LEVEL_UNKNOWN)
        return rsrpLevel;

    return SignalStrengthLevel::LEVEL_UNKNOWN;
}

Nb1NtnSignalStrengthInfo::Nb1NtnSignalStrengthInfo(
    int nb1NtnSignalStrength, int nb1NtnRsrp, int nb1NtnRsrq, int nb1NtnRssnr, int nb1NtnRssi) {

    LOG(DEBUG, __FUNCTION__, " Before range check, Signal Strength: ", nb1NtnSignalStrength,
        " RSRP: ", nb1NtnRsrp, " RSRQ: ", nb1NtnRsrq, " RSSNR: ", nb1NtnRssnr,
        " RSSI: ", nb1NtnRssi);
    signalStrength_
        = inRange(nb1NtnSignalStrength, MIN_NB1_NTN_SIGNAL_STRENGTH, MAX_NB1_NTN_SIGNAL_STRENGTH);
    rssi_  = inRange(nb1NtnRssi, MIN_NB1_NTN_RSSI, MAX_NB1_NTN_RSSI);
    rsrp_  = inRange(nb1NtnRsrp, MIN_NB1_NTN_RSRP, MAX_NB1_NTN_RSRP);
    rsrq_  = inRange(nb1NtnRsrq, MIN_NB1_NTN_RSRQ, MAX_NB1_NTN_RSRQ);
    rssnr_ = inRange(nb1NtnRssnr, MIN_NB1_NTN_RSSNR_LEVEL, MAX_NB1_NTN_RSSNR_LEVEL);
    LOG(DEBUG, __FUNCTION__, " After range check, Signal Strength: ", signalStrength_,
        " RSRP: ", rsrp_, " RSRQ: ", rsrq_, " RSSNR: ", rssnr_, " RSSI: ", rssi_);
}

const int Nb1NtnSignalStrengthInfo::getSignalStrength() const {
    return signalStrength_;
}

const int Nb1NtnSignalStrengthInfo::getRsrq() const {
    return rsrq_;
}

const int Nb1NtnSignalStrengthInfo::getRssnr() const {
    return rssnr_;
}

const int Nb1NtnSignalStrengthInfo::getDbm() const {
    return rsrp_;
}

const int Nb1NtnSignalStrengthInfo::getRssi() const {
    return rssi_;
}

const SignalStrengthLevel Nb1NtnSignalStrengthInfo::getLevel() const {

    SignalStrengthLevel rsrpLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((rsrp_ >= MIN_NB1_NTN_RSRP) && (rsrp_ <= MAX_NB1_NTN_RSRP)) {
        rsrpLevel = calculateLevel(rsrp_, nb1NtnRsrpLevelMap);
    }

    SignalStrengthLevel rsnrLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((rssnr_ >= MIN_NB1_NTN_RSSNR_LEVEL) && (rssnr_ <= MAX_NB1_NTN_RSSNR_LEVEL)) {
        rsnrLevel = calculateLevel(rssnr_, nb1NtnRssnrLevelMap);
    }

    // Valid values are (0-63, 99) as defined in TS 36.331
    SignalStrengthLevel sigStrengthLevel = SignalStrengthLevel::LEVEL_UNKNOWN;
    if ((signalStrength_ >= MIN_NB1_NTN_SIGNAL_STRENGTH)
        && (signalStrength_ <= MAX_NB1_NTN_SIGNAL_STRENGTH)) {
        sigStrengthLevel = calculateLevel(rssnr_, nb1NtnRssnrLevelMap);
    }

    // Give preference to rsrpLevel
    if (rsrpLevel != SignalStrengthLevel::LEVEL_UNKNOWN
        && rsnrLevel != SignalStrengthLevel::LEVEL_UNKNOWN) {
        return (rsrpLevel > rsnrLevel ? rsrpLevel : rsnrLevel);
    }

    if (rsnrLevel != SignalStrengthLevel::LEVEL_UNKNOWN)
        return rsnrLevel;

    if (rsrpLevel != SignalStrengthLevel::LEVEL_UNKNOWN)
        return rsrpLevel;

    // if we don't have valid rsrp and rssnr values use signal strength level
    return sigStrengthLevel;
}

}  // end of namespace tel

}  // end of namespace telux
