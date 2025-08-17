from ctypes import *
from enum import IntEnum
import sys,os,platform

if(platform.system()=='Linux'):
  dll_name = 'sensorproc.so'
else:
  dll_name = 'sensorproc.dll'

dllabspath = os.path.dirname(os.path.abspath(__file__)) + os.path.sep + dll_name
cfun=CDLL(dllabspath)

#macros used
MAX_ECG_CHAN 	   = 8
MAX_ACCEL_CHAN     = 3

ECG_FS		= 1e6/4096.0

PKT_MERGE_CNT		= 10
PKT_DURATION_MS		= 100
RESP_FS			= float(1e6/(4096*16))
#RESP_SAMP_PER_MS	= RESP_FS/1000.0
#MAX_RESP_SAMP		= int(PKT_MERGE_CNT*PKT_DURATION_MS*RESP_SAMP_PER_MS+2)
MAX_RESP_SAMP_PACKET    = 2
MAX_RESP_SAMP           = (PKT_MERGE_CNT * MAX_RESP_SAMP_PACKET)
BUFFER_SIZE_SQITONE	= 144
APNEADETLEN		= 128
LPFNTAP			= 200
MAXSBDELAY		= 250
KSQIWINDOWWIDTH		= 1221
ECG_SQIBUFLEN 		= MAXSBDELAY+KSQIWINDOWWIDTH
EDR_ECG_MEMLEN		= 800
NSUM 			= 32
#ECG_SAMP_PER_MS		= float(ECG_FS/1000.0)
#MAX_ECG_SAMP	   	= int(PKT_MERGE_CNT*PKT_DURATION_MS*ECG_SAMP_PER_MS+2)
MAX_ECG_SAMP_PACKET     = 25
MAX_ECG_SAMP            = (PKT_MERGE_CNT*MAX_ECG_SAMP_PACKET)
MAX_ACCEL_SAMP_PACKET	= 8
MAX_ACCEL_SAMP 		= MAX_ACCEL_SAMP_PACKET*PKT_MERGE_CNT
HR_EST_LEAD_B 		= 2
MAX_TEMP_SAMP           = 11

MAX_POSSIBLE_DERIVED_LEADS = 18
MAX_ECG_ELCTD      = 16
MAX_ECG_LEADS      = 2
ECG_SAMP_INVLD     = -524288
INVALIDSAMP        = -32768
MAX_LEAD_CHAR      = 30

class CtypesEnum(IntEnum):
    def __init__(self, value):
        self._as_parameter = int(value)

class stateTypeDef(CtypesEnum):
    INIT_SETTLE = 0
    LEARN_THR   = 1
    SEARCH      = 2
    BLANK       = 3

class FSTypeDef(CtypesEnum):
   FS_TYPE_244SPS = 0
   FS_TYPE_976SPS = 1

class ecgElectrodeDef(CtypesEnum):
    ELECTRODE_NC      = 16
    ELECTRODE_RA      =  1
    ELECTRODE_LA      =  0
    ELECTRODE_LL      =  2
    ELECTRODE_RL      =  4
    ELECTRODE_V1      =  3
    ELECTRODE_V2      =  5
    ELECTRODE_V3      =  6
    ELECTRODE_V4      =  7
    ELECTRODE_V5      =  8
    ELECTRODE_V6      =  9
    ELECTRODE_T1      = 10
    ELECTRODE_T2      = 11
    ELECTRODE_RU      = 15
    ELECTRODE_LU      = 12
    ELECTRODE_LD      = 13
    ELECTRODE_RD      = 14
    #ELECTRODE_RSVD    = 15

#parameter size that can get updated
ecgIn_datatype   = c_int32 * MAX_ECG_SAMP
ecgOut_datatype  = c_int32 * MAX_ECG_SAMP
ecgOut_N_dataType= c_uint16* MAX_ECG_LEADS
respIn_datatype  = c_int32 * MAX_RESP_SAMP
respOut_datatype = c_int16 * MAX_RESP_SAMP
accel_datatype	 = c_int16 * MAX_ACCEL_SAMP
tempIn_datatype  = c_int16 * MAX_TEMP_SAMP
tempOut_datatype = c_int16 * MAX_TEMP_SAMP

class EcgInDataDef(Structure):
    _fields_ = [
                  ("ecg_in", c_void_p * MAX_ECG_CHAN),
                  ("N_ecg_in", c_uint16 * MAX_ECG_CHAN),
               ]
class EcgInConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
                  ("iagainadc_1mv_high", c_uint16 * MAX_ECG_CHAN),
                  ("iagainadc_1mv_low", c_uint16 * MAX_ECG_CHAN),
                  ("ecg_in_code_per_mV", c_uint16 * MAX_ECG_LEADS),
               ]
class EcgOutDataDef(Structure):
    _fields_ = [
                  ("ecg_out", c_void_p * MAX_ECG_LEADS),
                  ("N_ecg_out", c_uint16 * MAX_ECG_LEADS),
               ]
class EcgOutConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
                  ("ecg_out_code_per_mV", c_uint16 * MAX_ECG_LEADS),
                  ("ecg_out_map", (c_char * MAX_LEAD_CHAR) * MAX_ECG_LEADS),
                  ("leadoff_out", c_bool * MAX_ECG_LEADS),
               ]
class RespInDataDef(Structure):
    _fields_ = [
                  ("resp_in", c_void_p),
                  ("N_resp_in", c_uint8),
               ]
class RespInConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
                  ("resp1ohm_low", c_uint16),
                  ("resp1ohm_high", c_uint16),
                  ("resp_in_code_per_ohm", c_uint16),
                  ("RespirationCH", c_uint8),
               ]
class RespOutDataDef(Structure):
    _fields_ = [
                  ("resp_out", c_void_p),
                  ("N_resp_out", c_uint8),
                  ("edr_out", c_void_p),
                  ("N_edr_out", c_uint8),
               ]
class RespOutConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
                  ("resp_out_code_per_ohm", c_uint16),
		  ("leadoff", c_bool),
               ]
class RROutDataDef(Structure):
    _fields_ = [
                  ("resp_rate_brpm", c_void_p),
                  ("N_resp_rate_brpm", c_uint16),
               ]
class RROutConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
                  ("rr_out_mapping", c_char * 20),
               ]
class AccelInDataDef(Structure):
    _fields_ = [
                  ("accel_in", c_void_p * MAX_ACCEL_CHAN),
                  ("N_accel_in", c_uint16 * MAX_ACCEL_CHAN),
               ]
class AccelInConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
                  ("accel_code_per_g", c_uint16),
               ]
class AccelOutDataDef(Structure):
    _fields_ = [
                  ("accel_out", c_void_p * MAX_ACCEL_CHAN),
                  ("N_accel_out", c_uint16 * MAX_ACCEL_CHAN),
                  ("motion_type", c_void_p),
                  ("roll", c_void_p),
                  ("pitch", c_void_p),
               ]
class AccelOutConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
               ]
class AccelParamsOutDataDef(Structure):
    _fields_ = [
                  ("posture", c_void_p),
                  ("activity", c_void_p),
                  ("N_accelparams_out", c_uint16),
               ]
class AccelParamsOutConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
               ]
class StatusInDef(Structure):
    _fields_ = [
                  ("iagain", c_uint8 * MAX_ECG_CHAN),
                  ("electrodeoff", c_bool * MAX_ECG_ELCTD),
               ]
class HrOutDataDef(Structure):
    _fields_ = [
                  ("heart_rate_bpm", c_void_p),
                  ("N_heart_rate_bpm", c_uint16),
                  ("RR_interval", c_void_p),
               ]
class HrOutConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
                  ("hr_out_mapping", c_char * 20),
               ]
class SignalparamsOutDataDef(Structure):
    _fields_ = [
                  ("beat_delay", c_void_p),
                  ("N_beat_delay", c_uint16),
               ]
class SignalparamsOutConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
               ]
class TempInDataDef(Structure):
    _fields_ = [
                  ("temp_in", c_void_p),
                  ("N_temp_in", c_uint8)
               ]

class TempInConfDef(Structure):
    _fields_ = [  ("slope", c_int32),
                  ("constant",c_int32),
                  ("ambTemp", c_uint16),
                  ("alpha",c_int32),
                  ("beta", c_int32),
                  ("gamma", c_int32)
               ]

class TempOutDataDef(Structure):
    _fields_ = [
                  ("temp_out", c_void_p),
                  ("N_temp_out", c_uint8)
               ]

class TempOutConfDef(Structure):
    _fields_ = [
                  ("spacing", c_uint32),
                  ("N_codes_per_degree", c_uint8),
               ]
class EcgInDef(Structure):
    _fields_ = [
                  ("data", EcgInDataDef),
                  ("config", EcgInConfDef),
               ]
class EcgOutDef(Structure):
    _fields_ = [
                  ("data", EcgOutDataDef),
                  ("config", EcgOutConfDef),
               ]
class RespInDef(Structure):
    _fields_ = [
                  ("data", RespInDataDef),
                  ("config", RespInConfDef),
               ]
class RespOutDef(Structure):
    _fields_ = [
                  ("data", RespOutDataDef),
                  ("config", RespOutConfDef),
               ]
class RROutDef(Structure):
    _fields_ = [
                  ("data", RROutDataDef),
                  ("config", RROutConfDef),
               ]
class AccelInDef(Structure):
    _fields_ = [
                  ("data", AccelInDataDef),
                  ("config", AccelInConfDef),
               ]
class AccelOutDef(Structure):
    _fields_ = [
                  ("data", AccelOutDataDef),
                  ("config", AccelOutConfDef),
               ]
class AccelParamsOutDef(Structure):
    _fields_ = [
                  ("data", AccelParamsOutDataDef),
                  ("config", AccelParamsOutConfDef),
               ]
class HrOutDef(Structure):
    _fields_ = [
                  ("data", HrOutDataDef),
                  ("config", HrOutConfDef),
               ]
class SignalparamsOutDef(Structure):
    _fields_ = [
                  ("data", SignalparamsOutDataDef),
                  ("config", SignalparamsOutConfDef),
               ]
class TempInDef(Structure):
    _fields_ = [
                  ("data",TempInDataDef),
                  ("config", TempInConfDef)
               ]

class TempOutDef(Structure):
    _fields_ = [
                  ("data", TempOutDataDef),
                  ("config", TempOutConfDef)
               ]
class SensorInputDataDef(Structure):
    _fields_ = [
                  ("EcgIn", EcgInDef),
                  ("RespIn", RespInDef),
                  ("AccelIn", AccelInDef),
                  ("StatusIn", StatusInDef),
                  ("TempIn", TempInDef)
               ]
class SensorOutputDataDef(Structure):
    _fields_ = [
                  ("EcgOut", EcgOutDef),
                  ("RespOut", RespOutDef),
                  ("AccelOut", AccelOutDef),
                  ("HrOut", HrOutDef),
                  ("SignalparamsOut", SignalparamsOutDef),
                  ("RrOut", RROutDef),
                  ("TempOut", TempOutDef),
                  ("AccelParamsOut", AccelParamsOutDef)
               ]

class SensorDataDef(Structure):
    _fields_ = [
                  ("sensorIn", SensorInputDataDef),
                  ("sensorOut", SensorOutputDataDef),
               ]

iagainadc_size   = c_uint16 * MAX_ECG_CHAN

def ecgconfig_parsing(Config):
  ecgparams  = EcgInConfDef()
  ecgparams.iagainadc_1mv_high = (iagainadc_size)(*Config['SensorCalibration']['IAConvHi1mv'])
  ecgparams.iagainadc_1mv_low  = (iagainadc_size)(*Config['SensorCalibration']['IAConvLo1mv'])
  if(Config['ConfigurePatch']['ECGChSps'][0] == 32): #TODO: only first channel spacing
    ecgparams.spacing = 4096
  elif(Config['ConfigurePatch']['ECGChSps'][0] == 8):
    ecgparams.spacing = 1024
  if("ECGCodePermv" in list(Config["SensorCalibration"].keys())):
    for i in range(MAX_ECG_LEADS):
      ecgparams.ecg_in_code_per_mV[i] = Config["SensorCalibration"]["ECGCodePermv"]
  else:
    print("Warning :relaylib version <= 3.0.8")
    for i in range(MAX_ECG_LEADS):
      ecgparams.ecg_in_code_per_mV[i] = Config['SensorCalibration']['IAConvHi1mv'][0]
  return ecgparams

def ecg_datain_parsing(dataIn):
  data_in      = [(ecgIn_datatype)()]*MAX_ECG_CHAN
  validSamples = [0]*MAX_ECG_CHAN
  for ii in range(MAX_ECG_CHAN):
    if('ECG%d'%ii in list(dataIn['SensorData'].keys())):
      ecgseg = dataIn['SensorData']['ECG%d'%ii]
      validSamples[ii] = len(ecgseg)
      data_in[ii]      = (ecgIn_datatype)(*ecgseg)
  return data_in,validSamples

def resp_datain_parsing(dataIn):
   data_in    = (respIn_datatype)()
   validSamples = 0
   if('Respiration' in list(dataIn['SensorData'].keys())):
     respseg    = dataIn['SensorData']['Respiration']
     data_in    = (respIn_datatype)(*respseg)
     validSamples  = len(respseg)
   return data_in, validSamples

def temp_datain_parsing(dataIn):
   data_in    = (tempIn_datatype)()
   validSamples = 0
   if('Temperature' in list(dataIn['SensorData'].keys())):
     tempseg    = dataIn['SensorData']['Temperature']
     data_in    = (tempIn_datatype)(*tempseg)
     validSamples = len(tempseg)
   return data_in, validSamples

def binary_conversion(num,lsb_position,bit_width):
   st = bin(num)[2:]
   conv_array = [int(st[i]) if i>=0 else 0 for i in range(len(st)-lsb_position-1,len(st)-bit_width-lsb_position-1,-1)]
   return conv_array

def divide_chunks(l, n):
  for i in range(0, len(l), n):
    yield l[i:i + n]
