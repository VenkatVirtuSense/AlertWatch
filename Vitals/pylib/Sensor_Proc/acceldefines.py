from ctypes import *
import sys

from . import common_sp as common

activity_datatype   = c_int * common.MAX_ACCEL_SAMP
roll_datatype       = c_int16 * common.MAX_ACCEL_SAMP
pitch_datatype      = c_int16 * common.MAX_ACCEL_SAMP
posture_datatype    = c_int * common.MAX_ACCEL_SAMP
ACC_NBLOCK          = 50

class acceliirlpfTypeDef(Structure):
    _fields_ = [
                  ("ynm1", c_float),
                  ("coeff", c_float),
               ]
class acceliirhpfTypeDef(Structure):
    _fields_ = [
                  ("ynm1", c_float),
                  ("xnm1", c_float),
                  ("coeff", c_float),
               ]

class motiondetTypeDef(Structure):
    _fields_ = [
                  ("motion_type", c_int),
                  ("transientcnt", c_uint16),
                  ("notransientcnt", c_uint16),
                  ("transientcnt1", c_uint16),
                  ("cnt", c_uint16),
                  ("FILTER_SETTLING", c_uint16),
                  ("ax_buf", c_int16 * (ACC_NBLOCK+1)),
                  ("ay_buf", c_int16 * (ACC_NBLOCK+1)),
                  ("az_buf", c_int16 * (ACC_NBLOCK+1)),
                  ("ax_filt_buf", c_int16 * (ACC_NBLOCK+1)),
                  ("ay_filt_buf", c_int16 * (ACC_NBLOCK+1)),
                  ("az_filt_buf", c_int16 * (ACC_NBLOCK+1)),
                  ("hpf_accel_x", acceliirhpfTypeDef),
                  ("hpf_accel_y", acceliirhpfTypeDef),
                  ("hpf_accel_z", acceliirhpfTypeDef),
                  ("POW_HOLD_CNT", c_uint8),
                  ("MAX_MIN_THR_LM", c_int16), 
                  ("MAX_MIN_THR_TRANSIENT", c_int16), 
                  ("REST_THR_HIGH", c_double),
                  ("REST_THR_LOW", c_double),
                  ("MOTION_THR_HIGH", c_double),
                  ("MOTION_THR_LOW", c_double),
               ]

class posturedetTypeDef(Structure):
    _fields_ = [
                  ("roll", c_int16),
                  ("pitch", c_int16),
                  ("roll_offset", c_int16),
                  ("pitch_offset", c_int16),
                  ("posture", c_int),
                  ("lpf_accel_x", acceliirlpfTypeDef),
                  ("lpf_accel_y", acceliirlpfTypeDef),
                  ("lpf_accel_z", acceliirlpfTypeDef),
                  ("N_motion_cnt", c_uint16),                  
                  ("ZERO_G_THR", c_int16),
                  ("LYING_THR_DEG", c_int16),
                  ("UPRIGHT_THR_DEG", c_int16),
                  ("N_MOTION_THR", c_int16),
               ]

class AccelStateDef(Structure):
    _fields_ = [
                  ("ds_cnt", c_uint8),
                  ("adc_code_per_g", c_uint16),
                  ("stateMotionDet", motiondetTypeDef),
                  ("statePostureDet", posturedetTypeDef)
               ]


