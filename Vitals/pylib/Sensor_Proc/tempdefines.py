from ctypes import *
import sys,os

from . import common_sp as common

def temp_param_parsing(stateConf):
  tempparams          = common.TempInConfDef()
  if('TempCalib' in list(stateConf['SensorCalibration'].keys())):
    tempparams.slope    = stateConf['SensorCalibration']['TempCalib'][0]
    tempparams.constant = stateConf['SensorCalibration']['TempCalib'][1]
    tempparams.ambTemp  = stateConf['SensorCalibration']['TempCalib'][2]
    tempparams.alpha    = stateConf['SensorCalibration']['TempCalib'][3]
    tempparams.beta     = stateConf['SensorCalibration']['TempCalib'][4]
    tempparams.gamma    = stateConf['SensorCalibration']['TempCalib'][5]
  else:
    print("Warning :relaylib version <= 3.0.8")
  return tempparams

def temp_datain_parsing(dataIn,en):
  temp_data_in, temp_validSamples = common.temp_datain_parsing(dataIn) 
  return temp_data_in, temp_validSamples

class LotParams(Structure):
   _fields_ = [
                ("alpha", c_int32),
                ("beta", c_int32),
                ("gamma", c_int32),
              ]

class TempStateDef(Structure):
   _fields_ = [
                ("slope",c_int32),
                ("constant",c_int32),
                ("lotParams", LotParams),
                ("ambTemp", c_uint16),
                ("thermResistance", c_uint32 * common.MAX_TEMP_SAMP),
              ]
