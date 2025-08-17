from ctypes import *
import sys,os

from . import common_sp as common

gainhigh_size    = c_uint8 * common.MAX_ECG_CHAN

def dyngain_param_parsing(stateConf):
  en = 0
  if('DynamicIAgaincomp' in list(stateConf['ConfigurationParams'].keys())):
    en = int(stateConf['ConfigurationParams']['DynamicIAgaincomp'] == 'Enable')
  return en

def dyngain_datain_parsing(dataIn,en):
  ecg_data_in, ecg_validSamples = common.ecg_datain_parsing(dataIn)
  resp_data_in, resp_validSamples = common.resp_datain_parsing(dataIn)
  iagain = common.binary_conversion(dataIn['SensorData']['IAGain'],0, common.MAX_ECG_CHAN)
  
  return ecg_data_in, ecg_validSamples, resp_data_in, resp_validSamples, iagain


class dynGainCompStateDef(Structure):
    _fields_ = [
                  ("iagain_scale_en", c_int8),
                  ("resp_ch_idx", c_uint8),
                  ("scale_factor_ecg", (c_float*2)*common.MAX_ECG_CHAN),
                  ("scale_factor_resp", c_float*2)
               ]
