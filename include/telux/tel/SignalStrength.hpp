/*
 *  Copyright (c) 2017-2020 The Linux Foundation. All rights reserved.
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

/**
 * @file       SignalStrength.hpp
 * @brief      SignalStrength is a container class for obtaining the LTE, GSM, WCDMA, NR5G,
 *             NB-IoT(NB1) NTN and NR5G-NTN signal strength parameters.
 */
#ifndef TELUX_TEL_SIGNALSTRENGTH_HPP
#define TELUX_TEL_SIGNALSTRENGTH_HPP

#include <memory>

#define INVALID_SIGNAL_STRENGTH_VALUE 0x7FFFFFFF

namespace telux {

namespace tel {

/** @addtogroup telematics_phone
 * @{ */

// forward declarations
class LteSignalStrengthInfo;
class GsmSignalStrengthInfo;
class WcdmaSignalStrengthInfo;
class Nr5gSignalStrengthInfo;
class Nb1NtnSignalStrengthInfo;
class Nr5gNtnSignalStrengthInfo;
/**
 * Defines all the signal levels that SignalStrength class can return
 * where level 1 is low and level 5 is high.
 */
enum class SignalStrengthLevel {
    LEVEL_1,
    LEVEL_2,
    LEVEL_3,
    LEVEL_4,
    LEVEL_5,
    LEVEL_UNKNOWN = -1,
};

/**
 * SignalStrength class provides access to LTE, GSM, WCDMA, NR5G, NB-IoT(NB1) NTN
 * and NR5G-NTN signal strengths.
 */
class SignalStrength {
 public:
    SignalStrength(std::shared_ptr<LteSignalStrengthInfo> lteSignalStrengthInfo,
        std::shared_ptr<GsmSignalStrengthInfo> gsmSignalStrengthInfo,
        std::shared_ptr<WcdmaSignalStrengthInfo> wcdmaSignalStrengthInfo,
        std::shared_ptr<Nr5gSignalStrengthInfo> nr5gSignalStrengthInfo,
        std::shared_ptr<Nb1NtnSignalStrengthInfo> nb1NtnSignalStrengthInfo,
        std::shared_ptr<Nr5gNtnSignalStrengthInfo> nr5gNtnSignalStrengthInfo);
    /**
     * Gives LTE signal strength instance.
     *
     * @returns Pointer to LTE signal strength instance that can be used to get
     * lte dbm, signal level values.
     */
    std::shared_ptr<LteSignalStrengthInfo> getLteSignalStrength();

    /**
     * Gives GSM signal strength instance.
     *
     * @returns Pointer to GSM signal strength instance that can be used to get
     * GSM dbm, signal level values.
     */
    std::shared_ptr<GsmSignalStrengthInfo> getGsmSignalStrength();

    /**
     * Gives WCDMA signal strength instance.
     *
     * @returns Pointer to WCDMA signal strength instance that can be used to get
     * WCDMA dbm, signal level values.
     */
    std::shared_ptr<WcdmaSignalStrengthInfo> getWcdmaSignalStrength();

    /**
     * Gives 5G NR signal strength instance.
     *
     * @returns Pointer to 5G NR signal strength instance that can be used to get 5G NR dbm and snr
     *          values.
     *
     */
    std::shared_ptr<Nr5gSignalStrengthInfo> getNr5gSignalStrength();

    /**
     * Gives NB-IoT(NB1) NTN signal strength instance.
     *
     * @returns Pointer to NB-IoT(NB1) NTN signal strength instance that can be used to get
     * NB-IoT(NB1) NTN dbm, signal level values.
     */
    std::shared_ptr<Nb1NtnSignalStrengthInfo> getNb1NtnSignalStrength();

    /** Gives NR5G-NTN signal strength information, or nullptr when unavailable. */
    std::shared_ptr<Nr5gNtnSignalStrengthInfo> getNr5gNtnSignalStrength();

 private:
    std::shared_ptr<LteSignalStrengthInfo> lteSS_;
    std::shared_ptr<GsmSignalStrengthInfo> gsmSS_;
    std::shared_ptr<WcdmaSignalStrengthInfo> wcdmaSS_;
    std::shared_ptr<Nr5gSignalStrengthInfo> nr5gSS_;
    std::shared_ptr<Nb1NtnSignalStrengthInfo> nb1NtnSS_;
    std::shared_ptr<Nr5gNtnSignalStrengthInfo> nr5gNtnSS_;
};

/**
 * LTE signal strength class provides methods to get details of lte signals like
 * dbm, signal level, reference signal-to-noise ratio, channel quality indicator and
 * signal strength.
 */
class LteSignalStrengthInfo {
 public:
    LteSignalStrengthInfo(int lteSignalStrength, int lteRsrp, int lteRsrq, int lteRssnr,
        int lteRssi = INVALID_SIGNAL_STRENGTH_VALUE);
    /**
     * Get signal level in the range.
     *
     * @returns Signal levels indicates the quality of signal being received by
     * the device.
     */
    const SignalStrengthLevel getLevel() const;

    /**
     * Get the signal strength in dBm.
     * (Valid value range [-140, -43] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns LTE dBm value.
     */
    const int getDbm() const;

    /**
     * Get the LTE signal strength which is calculated based on RSRP.
     * (Valid value range [0, 97] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns LTE signal strength.
     */
    const int getLteSignalStrength() const;

    /**
     * Get the Received Signal Strength Indicator(RSSI) in dBm
     * (Valid value range [-100, -25] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns LTE RSSI in dBm.
     */
    const int getRssi() const;

    /**
     * Get LTE reference signal receive quality in dB.
     * (Valid value range [-34, 3] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns LteRsrq.
     */
    const int getLteReferenceSignalReceiveQuality() const;

    /**
     * Get LTE reference signal signal-to-noise ratio, multiply by 0.1 to get SNR in dB.
     * (Valid value range [-200, +300] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     * (-200 = -20.0 dB, +300 = 30dB).
     *
     * @returns LteSnr.
     */
    const int getLteReferenceSignalSnr() const;

 private:
    int lteSignalStrength_;
    int lteRssi_;
    int lteRsrp_;
    int lteAsu_;
    int lteRsrq_;
    int lteRssnr_;
};

/**
 * GSM signal strength provides methods to get GSM signal strength in dBm and GSM signal
 * level.
 */
class GsmSignalStrengthInfo {
 public:
    GsmSignalStrengthInfo(int gsmSignalStrength, int gsmRssi = INVALID_SIGNAL_STRENGTH_VALUE);
    /**
     * Get signal level in the range.
     *
     * @returns Signal levels indicates the quality of signal being received by
     * the device.
     */
    const SignalStrengthLevel getLevel() const;

    /**
     * Get the signal strength in dBm.
     * (Valid value range [-113, -51] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     *
     * @returns GSM signal strength in dBm.
     */
    const int getDbm() const;

    /**
     * Get the Received Signal Strength Indicator(RSSI) in dBm.
     * (Valid value range [-100, -25] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     *
     * @returns GSM RSSI in dBm.
     */
    const int getRssi() const;

    /**
     * Get the GSM signal strength.
     * (Valid value range [0, 31] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     *
     * @returns GSM signal strength.
     */
    const int getGsmSignalStrength() const;

 private:
    int gsmSignalStrength_;
    int rssi_;
};

/**
 * WCDMA signal strength provides methods to get WCDMA signal strength in dBm and WCDMA
 * signal level.
 */
class WcdmaSignalStrengthInfo {
 public:
    WcdmaSignalStrengthInfo(int signalStrength, int wcdmaEcio, int wcdmaRscp,
        int wcdmaRssi = INVALID_SIGNAL_STRENGTH_VALUE);
    /**
     * Get signal level in the range.
     *
     * @returns Signal levels indicates the quality of signal being received by
     * the device.
     *
     */
    const SignalStrengthLevel getLevel() const;

    /**
     * Get the signal strength in dBm.
     * (Valid value range: RSCP [-120, 24] or RSSI [-113, -51] if RSCP is unavailable.
     * INVALID_SIGNAL_STRENGTH_VALUE indicates the signal strength is unavailable.)
     *
     * @returns WCDMA signal strength in dBm.
     *
     */
    const int getDbm() const;

    /**
     * Get the Received Signal Strength Indicator(RSSI) in dBm.
     * (Valid value range [-100, -25] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns WCDMA RSSI in dBm.
     */
    const int getRssi() const;

    /**
     * Get the WCDMA signal strength based on Received Signal Code Power(RSCP).
     * (Valid value range [0, 96] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns WCDMA signal strength.
     *
     */
    const int getSignalStrength() const;

    /**
     * Gets the WCDMA energy per chip to interference power ratio in dB.
     *
     * @returns The WCDMA energy per chip to interference power ratio. The valid range is
     * [-20, 0] and INVALID_SIGNAL_STRENGTH_VALUE, i.e., unavailable.
     *
     */
    const int getEcio() const;

    /**
     * Gets the WCDMA received signal code power in dBm.
     *
     * @returns The WCDMA received signal code power. The valid range is [-120,-24] and
     * INVALID_SIGNAL_STRENGTH_VALUE, i.e., unavailable.
     *
     */
    const int getRscp() const;

 private:
    int signalStrength_;
    int ecio_;
    int rscp_;
    int rssi_;
};

/**
 * 5G NR signal strength provides methods to get signal strength and signal-to-noise ratio.
 */
class Nr5gSignalStrengthInfo {
 public:
    Nr5gSignalStrengthInfo(int rsrp, int rsrq, int rssnr);
    /**
     * Get signal level in the range.
     *
     * @returns Signal levels indicates the quality of signal being received by
     *          the device.
     */
    const SignalStrengthLevel getLevel() const;

    /**
     * Get the NR signal strength which is calculated based on RSRP.
     * (Valid value range [0, 97] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns 5G NR signal strength.
     */
    const int getNr5gSignalStrength() const;

    /**
     * Get the signal strength in dBm.
     * (Valid value range [-156, -31] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     * INVALID_SIGNAL_STRENGTH_VALUE indicates that modem is not in ENDC connected mode.
     *
     * @returns 5G NR dBm value.
     */
    const int getDbm() const;

    /**
     * Get 5G NR reference signal receive quality in dB.
     * (Valid value range [-43, 20] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     * INVALID_SIGNAL_STRENGTH_VALUE indicates that modem is not in ENDC connected mode.
     *
     * @returns 5G NR rsrq.
     */
    const int getReferenceSignalReceiveQuality() const;

    /**
     * Get 5G NR reference signal signal-to-noise ratio, multiply by 0.1 to get SNR in dB.
     * (Valid value range [-230, +400] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     * (-230 = -23.0 dB, +400 = 40dB).
     * INVALID_SIGNAL_STRENGTH_VALUE indicates that modem is not in ENDC connected mode.
     *
     * @returns 5G NR signal-to-noise.
     */
    const int getReferenceSignalSnr() const;

 private:
    int nr5gAsu_;
    int rsrp_;
    int rsrq_;
    int rssnr_;
};

/**
 * NB-IoT(NB1) NTN signal strength class provides methods to get details of NB-IoT(NB1) NTN
 * signals like dbm, signal level, reference signal receive quality and reference signal-to-noise
 * ratio and signal strength.
 */
class Nb1NtnSignalStrengthInfo {
 public:
    Nb1NtnSignalStrengthInfo(int signalStrength, int rsrp, int rsrq, int rssnr,
        int rssi = INVALID_SIGNAL_STRENGTH_VALUE);
    /**
     * Get signal level in the range.
     *
     * @returns Signal levels indicates the quality of signal being received by
     * the device.
     */
    const SignalStrengthLevel getLevel() const;

    /**
     * Get the signal strength in dBm.
     * (Valid value range [-140, -44] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns NB1 NTN dBm value.
     */
    const int getDbm() const;

    /**
     * Get the Received Signal Strength Indicator(RSSI) in dBm
     * (Valid value range [-100, -25] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns NB1 NTN RSSI in dBm.
     */
    const int getRssi() const;

    /**
     * Get the NB1 NTN signal strength.
     * (Valid value range [0, 31] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns NB1 NTN signal strength.
     */
    const int getSignalStrength() const;

    /**
     * Get NB1 NTN reference signal receive quality in dB.
     * (Valid value range [-20, -3] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     *
     * @returns NB1 NTN reference signal receive quality.
     */
    const int getRsrq() const;

    /**
     * Get NB1 NTN reference signal signal-to-noise ratio, multiply by 0.1 to get SNR in dB.
     * (Valid value range [-200, +300] and INVALID_SIGNAL_STRENGTH_VALUE i.e. unavailable).
     * (-200 = -20.0 dB, +300 = 30dB).
     *
     * @returns NB1 NTN  signal-to-noise ratio.
     */
    const int getRssnr() const;

 private:
    int signalStrength_;
    int rsrp_;
    int rsrq_;
    int rssnr_;
    int rssi_;
};

/**
 * NR5G-NTN signal strength class provides methods to get signal strength,
 * signal level, RSRP, RSRQ and reference signal-to-noise ratio for the serving
 * NR-NTN cell.
 *
 */
class Nr5gNtnSignalStrengthInfo {
 public:
    Nr5gNtnSignalStrengthInfo(int rsrp, int rsrq, int rssnr);

    /**
     * Get the NR5G-NTN signal level.
     *
     * @returns Signal level indicating the quality of the received signal.
     */
    const SignalStrengthLevel getLevel() const;

    /**
     * Get the NR5G-NTN signal strength.
     *
     * Valid range is [0, 96]  INVALID_SIGNAL_STRENGTH_VALUE indicates
     * that the value is unavailable.
     *
     * @returns NR5G-NTN signal strength.
     */
    const int getNr5gNtnSignalStrength() const;

    /**
     * Get NR5G-NTN reference signal received power in dBm.
     *
     * Valid range is [-140, -44]. INVALID_SIGNAL_STRENGTH_VALUE indicates
     * that the value is unavailable.
     *
     * @returns NR5G-NTN RSRP in dBm.
     */
    const int getDbm() const;

    /**
     * Get NR5G-NTN reference signal receive quality in dB.
     *
     * Valid range is [-43, 20]. INVALID_SIGNAL_STRENGTH_VALUE indicates that
     * the value is unavailable.
     *
     * @returns NR5G-NTN RSRQ in dB.
     */
    const int getRsrq() const;

    /**
     * Get NR5G-NTN reference signal signal-to-noise ratio.
     *
     * The returned value is in units of 0.1 dB. Valid range is [-230, 400]
     * (-23.0 dB to 40.0 dB). INVALID_SIGNAL_STRENGTH_VALUE indicates that
     * the value is unavailable.
     *
     * @returns NR5G-NTN RSSNR in units of 0.1 dB.
     */
    const int getRssnr() const;

 private:
    int signalStrength_;
    int rsrp_;
    int rsrq_;
    int rssnr_;
    int rssi_;
};

/** @} */ /* end_addtogroup telematics_phone */

}  // End of namespace tel

}  // End of namespace telux

#endif  // TELUX_TEL_SIGNALSTRENGTH_HPP
