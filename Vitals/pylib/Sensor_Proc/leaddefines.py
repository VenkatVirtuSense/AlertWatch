from ctypes import *
import sys

from . import common_sp as common

MAX_POSSIBLE_ECG_LEADS  = 16
MAX_LEAD_CHAR      = 30
MAX_ECG_ELCTD      = 16

wiring_dataType  = (c_int8 * 2) * common.MAX_ECG_CHAN
elecoff_dataType = c_bool  * MAX_ECG_ELCTD

class EcgLeadStateDef(Structure):
    _fields_ = [
                  ("derived_lead_idx", c_int8 * (common.MAX_POSSIBLE_DERIVED_LEADS)),
                  ("derived_lead_key", c_int8 * MAX_POSSIBLE_ECG_LEADS),
                  ("derived_lead_key_text", (c_char * MAX_LEAD_CHAR) * MAX_POSSIBLE_ECG_LEADS),
                  ("derived_lead_type", c_uint8),
                  ("max_derived_lead", c_uint8),
                  ("elect_to_ch_map", c_uint8 * MAX_POSSIBLE_ECG_LEADS),
                  ("ch_to_elect_map", c_int8 * common.MAX_ECG_CHAN),
                  ("sign", c_int8 * common.MAX_ECG_CHAN),
               ]

class EcgLeadoffStateDef(Structure):
    _fields_ = [
                  ("leadoff_old", c_uint8),
                  ("leadoff_recovery", c_bool)
               ]

def wiring_info_parsing(broadcast_pkt):
  wiring             = wiring_dataType()

  wiring[0][0] = (broadcast_pkt['Capability']['ECGWiring'][0]>>8)&0xFF
  wiring[0][1] = (broadcast_pkt['Capability']['ECGWiring'][0])&0xFF
  wiring[1][0] = (broadcast_pkt['Capability']['ECGWiring'][1]>>8)&0xFF
  wiring[1][1] = (broadcast_pkt['Capability']['ECGWiring'][1])&0xFF
  wiring[2][0] = (broadcast_pkt['Capability']['ECGWiring'][2]>>8)&0xFF
  wiring[2][1] = (broadcast_pkt['Capability']['ECGWiring'][2])&0xFF
  wiring[3][0] = (broadcast_pkt['Capability']['ECGWiring'][3]>>8)&0xFF
  wiring[3][1] = (broadcast_pkt['Capability']['ECGWiring'][3])&0xFF
  wiring[4][0] = (broadcast_pkt['Capability']['ECGWiring'][4]>>8)&0xFF
  wiring[4][1] = (broadcast_pkt['Capability']['ECGWiring'][4])&0xFF
  wiring[5][0] = (broadcast_pkt['Capability']['ECGWiring'][5]>>8)&0xFF
  wiring[5][1] = (broadcast_pkt['Capability']['ECGWiring'][5])&0xFF
  wiring[6][0] = (broadcast_pkt['Capability']['ECGWiring'][6]>>8)&0xFF
  wiring[6][1] = (broadcast_pkt['Capability']['ECGWiring'][6])&0xFF
  wiring[7][0] = (broadcast_pkt['Capability']['ECGWiring'][7]>>8)&0xFF
  wiring[7][1] = (broadcast_pkt['Capability']['ECGWiring'][7])&0xFF
  return wiring
