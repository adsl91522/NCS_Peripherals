#     _____                _        __     _
#    /__   \_ __ __ _  ___| | __ /\ \ \___| |_
#      / /\/ '__/ _` |/ __| |/ //  \/ / _ \ __|
#     / /  | | | (_| | (__|   '/ /\  /  __/ |_
#     \_\  |_|  \__,_|\___|_|\_\_\ \_\\___|\__|
#
# Copyright (c) 2016-2017 Trackio International AG
# All rights reserved.
#

from typing import Optional, Tuple

from construct import Array, BitsInteger, BitStruct, ByteSwapped, Const, Container, Default, Enum, Flag, Int8ul, Int16ul, Int32ul, Padding, Struct
import struct

class UBlox:
    @staticmethod
    def ubx_chksum(data:bytes) -> Tuple[int,int]:
        ck_a = 0
        ck_b = 0
        for b in data:
            ck_a = (ck_a + b) & 0xff
            ck_b = (ck_b + ck_a) & 0xff
        return (ck_a, ck_b)

    @staticmethod
    def ubx_pkt(clsid:Tuple[int,int], payload:Optional[bytes]=None) -> bytes:
        if payload is None:
            payload = b''
        data = struct.pack('<BBH', *clsid, len(payload)) + payload
        return struct.pack('BB', 0xb5, 0x62) + data + struct.pack('BB', *UBlox.ubx_chksum(data))

    msgs = {
            # --------------------------------------------
            'NAV-PVT': {
                'clsid':    (0x01, 0x07),
                'con': None },
            # --------------------------------------------
            'NAV-SAT': {
                'clsid':    (0x01, 0x35),
                'con': None },
            # --------------------------------------------
            'CFG-PRT': {
                'clsid':    (0x06, 0x00),
                'con': Struct(
                    'portID'            / Int8ul,
                    'reserved1'         / Default(Int8ul, 0),
                    'txReady'           / Default(ByteSwapped(BitStruct(
                        'thres'         / Default(Flag, False),
                        Padding(8),
                        'pin'           / Default(Flag, False),
                        Padding(4),
                        'pol'           / Default(Flag, False),
                        'en'            / Default(Flag, False))), Container()),
                    'mode'              / Default(ByteSwapped(BitStruct(
                        Padding(18),
                        'nStopBits'     / Default(Enum(BitsInteger(2),
                            SB1         = 0,
                            SB1_5       = 1,
                            SB2         = 2,
                            SB0_5       = 3), 0),
                        'parity'        / Default(Enum(BitsInteger(3),
                            EVEN        = 0,
                            ODD         = 1,
                            NONE        = 4), 4),
                        Padding(1),
                        'charLen'       / Default(Enum(BitsInteger(2),
                            B5          = 0,
                            B6          = 1,
                            B7          = 2,
                            B8          = 3), 3),
                        Padding(6))), Container()),
                    'baudRate'          / Default(Int32ul, 9600),
                    'inProtoMask'       / Default(ByteSwapped(BitStruct(
                        Padding(10),
                        'inRtcm3'       / Default(Flag, False),
                        Padding(2),
                        'inRtcm'        / Default(Flag, False),
                        'inNmea'        / Default(Flag, False),
                        'inUbx'         / Default(Flag, False))), Container()),
                    'outProtoMask'      / Default(ByteSwapped(BitStruct(
                        Padding(10),
                        'outRtcm3'      / Default(Flag, False),
                        Padding(3),
                        'outNmea'       / Default(Flag, False),
                        'outUbx'        / Default(Flag, False))), Container()),
                    'flags'             / Default(ByteSwapped(BitStruct(
                        Padding(14),
                        'extendedTxTimeout' / Default(Flag, False),
                        Padding(1))), Container()),
                    'reserved2'         / Default(Array(2, Int8ul), (0, 0)))},
            # --------------------------------------------
            'CFG-MSG': {
                'clsid':    (0x06, 0x01),
                'con': Struct(
                    'msgClass'          / Int8ul,
                    'msgID'             / Int8ul,
                    'rate'              / Int8ul)},
            # --------------------------------------------
            'CFG-RXM': {
                'clsid':    (0x06, 0x11),
                'con': Struct(
                    'reserved1'         / Default(Int8ul, 0),
                    'lpMode'            / Default(Enum(Int8ul,
                            CONT        = 0,
                            PSM         = 1), 0))},
            # --------------------------------------------
            'CFG-NAVX5': {
                'clsid':    (0x06, 0x23),
                'con': Struct(
                    'version'           / Const(2, Int16ul),
                    'mask1'             / Default(ByteSwapped(BitStruct(
                        Padding(1),
                        'aop'           / Default(Flag, False),
                        'ppp'           / Default(Flag, False),
                        Padding(2),
                        'ackAid'        / Default(Flag, False),
                        'wknRoll'       / Default(Flag, False),
                        Padding(2),
                        'initial3dfix'  / Default(Flag, False),
                        Padding(2),
                        'minCno'        / Default(Flag, False),
                        'minMax'        / Default(Flag, False),
                        Padding(2))), Container()),
                    'mask2'             / Default(ByteSwapped(BitStruct(
                        Padding(25),
                        'adr'           / Default(Flag, False),
                        Padding(6))), Container()),
                    'reserved1'         / Default(Array(2, Int8ul), (0, 0)),
                    'minSVs'            / Default(Int8ul, 0),
                    'maxSVs'            / Default(Int8ul, 0),
                    'minCNO'            / Default(Int8ul, 0),
                    'reserved2'         / Default(Int8ul, 0),
                    'iniFix3D'          / Default(Int8ul, 0),
                    'reserved3'         / Default(Array(2, Int8ul), (0, 0)),
                    'ackAiding'         / Default(Int8ul, 0),
                    'wknRollover'       / Default(Int16ul, 0),
                    'reserved4'         / Default(Array(6, Int8ul), (0, 0, 0, 0, 0, 0)),
                    'usePPP'            / Default(Int8ul, 0),
                    'aopCfg'            / Default(Int8ul, 0),
                    'reserved5'         / Default(Array(2, Int8ul), (0, 0)),
                    'aopOrbMaxErr'      / Default(Int16ul, 0),
                    'reserved6'         / Default(Array(4, Int8ul), (0, 0, 0, 0)),
                    'reserved7'         / Default(Array(3, Int8ul), (0, 0, 0)),
                    'useADR'            / Default(Int8ul, 0))},
            # --------------------------------------------
            'CFG-TP5': {
                'clsid':    (0x06, 0x31),
                'con': Struct(
                    'tpIdx'             / Default(Int8ul, 0),
                    'version'           / Const(1, Int8ul),
                    'reserved1'         / Default(Array(2, Int8ul), (0, 0)),
                    'antCableDelay'     / Default(Int16ul, 0),
                    'rfGroupDelay'      / Default(Int16ul, 0),
                    'freqPeriod'        / Default(Int32ul, 0),
                    'freqPeriodLock'    / Default(Int32ul, 0),
                    'pulseLenRatio'     / Default(Int32ul, 0),
                    'pulseLenRatioLock' / Default(Int32ul, 0),
                    'userConfigDelay'   / Default(Int32ul, 0),
                    'flags'             / Default(ByteSwapped(BitStruct(
                        Padding(18),
                        'syncMode'      / Default(BitsInteger(3), 0),
                        'gridUtcGnss'   / Default(Enum(BitsInteger(4),
                            UTC         = 0,
                            GPS         = 1,
                            GLONASS     = 2,
                            BEIDOU      = 3,
                            GALILEO     = 4), 0),
                        'polarity'      / Default(Flag, False),
                        'alignToTow'    / Default(Flag, False),
                        'isLength'      / Default(Flag, False),
                        'isFreq'        / Default(Flag, False),
                        'lockedOtherSet'/ Default(Flag, False),
                        'lockGnssFreq'  / Default(Flag, False),
                        'active'        / Default(Flag, False))), Container()))},
            # --------------------------------------------
            'CFG-PM2': {
                'clsid':    (0x06, 0x3B),
                'con': Struct(
                    'version'           / Const(2, Int8ul),
                    'reserved1'         / Default(Int8ul, 0),
                    'maxStartupStateDur'/ Default(Int8ul, 0),
                    'reserved2'         / Default(Int8ul, 0),
                    'flags'             / Default(ByteSwapped(BitStruct(
                        Padding(13),
                        'mode'          / Default(Enum(BitsInteger(2),
                            PSMOO       = 0,
                            PSMCT       = 1), 0),
                        'doNotEnterOff' / Default(Flag, False),
                        Padding(3),
                        'updateEPH'     / Default(Flag, False),
                        'updateRTC'     / Default(Flag, False),
                        'waitTimeFix'   / Default(Flag, False),
                        'limitPeakCurr' / Default(Enum(BitsInteger(2),
                            DISABLED    = 0,
                            ENABLED     = 1), 0),
                        Padding(1),
                        'extintBackup'  / Default(Flag, False),
                        'extintWake'    / Default(Flag, False),
                        'extintSel'     / Default(Flag, False),
                        Padding(4))), Container()),
                    'updatePeriod'      / Default(Int32ul, 0),
                    'searchPeriod'      / Default(Int32ul, 0),
                    'gridOffset'        / Default(Int32ul, 0),
                    'onTime'            / Default(Int16ul, 0),
                    'minAcqTime'        / Default(Int16ul, 0),
                    'reserved3'         / Default(Array(20, Int8ul), (0,) * 20),
                    'extintInactivityMs'/ Default(Int32ul, 0))},
            # --------------------------------------------
            'MON-HW': {
                'clsid':    (0x0A, 0x09),
                'con': None }
            # --------------------------------------------
                }

    @staticmethod
    def ubx_msg(typ:str, params:dict) -> bytes:
        pl = UBlox.msgs[typ]['con'].build(params)
        return UBlox.ubx_pkt(UBlox.msgs[typ]['clsid'], pl)

    @staticmethod
    def cdef(typ:str, params:dict) -> None:
        pkt = UBlox.ubx_msg(typ, params)
        s = ''.join(['\\x%02x' % b for b in pkt])
        print('"' + s + '", ' + str(len(pkt)))

    @staticmethod
    def clsid(typ:str) -> dict:
        clsid = UBlox.msgs[typ]['clsid']
        return {'msgClass':clsid[0], 'msgID':clsid[1]}


# UBlox.cdef('CFG-PRT', {'portID':1, 'inProtoMask':{'inUbx':True}, 'outProtoMask':{'outUbx': True}})
# UBlox.cdef('CFG-MSG', {**UBlox.clsid('NAV-PVT'), 'rate':1})
# UBlox.cdef('CFG-PM2', {'flags':{'mode':'PSMCT', 'doNotEnterOff':True}, 'updatePeriod':1000, 'onTime':30})
# UBlox.cdef('CFG-NAVX5', { 'mask1': {'ackAid': True}, 'mask2': {}, 'ackAiding': 1})
# UBlox.cdef('CFG-TP5', { 'freqPeriod': 1, 'pulseLenRatio': 0, 'freqPeriodLock': 1, 'pulseLenRatioLock': 0xffff, 'flags': { 'lockedOtherSet': True, 'lockGnssFreq': True, 'alignToTow': True, 'isFreq': True, 'active': True, 'polarity': True, 'gridUtcGnss': 'GPS', 'syncMode': 1 } })
