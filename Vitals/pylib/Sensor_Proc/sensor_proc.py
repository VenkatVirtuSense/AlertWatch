from ctypes import *
from enum import IntEnum
from itertools import islice
import sys,os

from .dynIAgaindefines import *
from .leaddefines import *
from .hrdefines import *
from .filterdefines import *
from .respdefines import *
from .tempdefines import *
from .acceldefines import *
from .common_sp import *

class ModuleConfig(Structure):
    _fields_ = [
                  ("dyniagainEn", c_int8),
                  ("resetEn", c_uint8),
                  ("wiring", ((c_int8 * 2)* MAX_ECG_CHAN)),
                  ("filterType", FilterDef),
                  ("hrconfig", HRInConfig),
                  ("RR_type", c_int), #resprateTypeDef
                  ("RespArtifactRemovalType", c_int), #respArtifactRemovalTypeDef
                  ("edrFSType", c_int), #edrFSTypeDef
               ]

class SensorStateDef(Structure):
    _fields_ = [
                  ("GainState", dynGainCompStateDef),
                  ("EcgleadState", EcgLeadStateDef),
                  ("LeadoffState", EcgLeadoffStateDef),
                  ("config", ModuleConfig),
                  ("ECGFILTERState", structecgStateDef * MAX_ECG_LEADS),
                  ("hrState", HeartRateCombineDef),
                  ("RRTTIState", RRTTIDef),
                  ("RREDRState", RREDRDef * MAX_ECG_LEADS),
                  ("RRCombineState", RRCombineDef),
                  ("AccelState", AccelStateDef),
                  ("TempState", TempStateDef)
               ]


class SensorProc:
  def __init__(self,conf):
    self.data    = SensorDataDef()
    self.state   = SensorStateDef()
    self.ecgmap  = []
    self.ouput_data_mapping()
    self.sensor_proc_init()
    self.sensor_proc_config(conf)

  def ouput_data_mapping(self):
    self.ecgout         = [common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype(), common.ecgOut_datatype()]  #ecgch output array
    self.respout        = respIn_datatype() #resp out sample array
    self.accel_x        = accel_datatype()
    self.accel_y        = accel_datatype()
    self.accel_z        = accel_datatype()
    self.hr_out         = hrOut_datatype()
    self.beat_delay     = beat_datatype()
    self.RR_interval    = beat_datatype()
    self.edr_out        = respOut_datatype()
    self.resp_rate      = respOut_datatype()
    self.tempout        = tempOut_datatype()
    self.motion_type	= activity_datatype()
    self.roll_out	= roll_datatype()
    self.pitch_out      = pitch_datatype()
    self.posture_out    = posture_datatype()
    self.activity_out	= activity_datatype()

    #sensor_proc output arrays
    for i in range(MAX_ECG_LEADS):
      self.data.sensorOut.EcgOut.data.ecg_out[i]    = c_void_p(addressof(self.ecgout[i]))
    self.data.sensorOut.RespOut.data.resp_out       = c_void_p(addressof(self.respout))
    self.data.sensorOut.RespOut.data.edr_out        = c_void_p(addressof(self.edr_out))
    self.data.sensorOut.RrOut.data.resp_rate_brpm   = c_void_p(addressof(self.resp_rate))
    self.data.sensorOut.HrOut.data.heart_rate_bpm   = c_void_p(addressof(self.hr_out))
    self.data.sensorOut.SignalparamsOut.data.beat_delay  = c_void_p(addressof(self.beat_delay))
    self.data.sensorOut.HrOut.data.RR_interval      = c_void_p(addressof(self.RR_interval))
    self.data.sensorOut.AccelOut.data.accel_out[0]  = c_void_p(addressof(self.accel_x))
    self.data.sensorOut.AccelOut.data.accel_out[1]  = c_void_p(addressof(self.accel_y))
    self.data.sensorOut.AccelOut.data.accel_out[2]  = c_void_p(addressof(self.accel_z))
    self.data.sensorOut.TempOut.data.temp_out       = c_void_p(addressof(self.tempout))
    self.data.sensorOut.AccelOut.data.motion_type    = c_void_p(addressof(self.motion_type))
    self.data.sensorOut.AccelOut.data.roll          = c_void_p(addressof(self.roll_out))
    self.data.sensorOut.AccelOut.data.pitch         = c_void_p(addressof(self.pitch_out))
    self.data.sensorOut.AccelParamsOut.data.posture = c_void_p(addressof(self.posture_out))
    self.data.sensorOut.AccelParamsOut.data.activity= c_void_p(addressof(self.activity_out))

  def datain_parsing(self,dataIn):
    ecg_in      = [(ecgIn_datatype)()]*MAX_ECG_CHAN
    ecg_samples = [0]*MAX_ECG_CHAN
    resp        = (respIn_datatype)()
    n_resp      = 0
    accel       = [(accel_datatype)()]*3
    n_accel     = 0
    iagain      = [0]*MAX_ECG_CHAN

    ecg_in,ecg_samples = ecg_datain_parsing(dataIn)
       
    if('IAGain' in list(dataIn['SensorData'].keys())):       
        iagain = common.binary_conversion(dataIn['SensorData']['IAGain'],0, common.MAX_ECG_CHAN)

    if('Respiration' in list(dataIn['SensorData'].keys())):
      resp,n_resp = resp_datain_parsing(dataIn)
    if('ACCEL_X' in list(dataIn['SensorData'].keys())):
      accel[0]  = (accel_datatype)(*dataIn['SensorData']['ACCEL_X'])
      n_accel   = len(dataIn['SensorData']['ACCEL_X'])
    if('ACCEL_Y' in list(dataIn['SensorData'].keys())):
      accel[1]  = (accel_datatype)(*dataIn['SensorData']['ACCEL_Y'])
    if('ACCEL_Z' in list(dataIn['SensorData'].keys())):
      accel[2]  = (accel_datatype)(*dataIn['SensorData']['ACCEL_Z'])
    temp, n_temp = common.temp_datain_parsing(dataIn)


    leadoffval = [0] * MAX_ECG_ELCTD
    if "LeadStatus" in dataIn['SensorData']:
        intval = dataIn['SensorData']['LeadStatus']
        binval = bin(intval).split('b')[1] #binval format {'RU','RD','LD','LU','T2','T1','V6','V5','V4','V3','V2','RL','V1','LL','RA','LA'} #TLV format 3.0.3
        index = 0
        for i in range(len(binval)-1,-1,-1):
           leadoffval[index] = int(binval[i])
           index+=1;
    return ecg_in,ecg_samples,resp,n_resp,accel,n_accel,temp,n_temp,iagain,leadoffval

  def input_data_mapping(self,ecg_data,n_ecg,resp,n_resp,accel,n_accel,temp,n_temp,iagain,leadoffval):
    for ii in range(MAX_ECG_CHAN):
      self.data.sensorIn.EcgIn.data.ecg_in[ii]   = c_void_p(addressof(ecg_data[ii]))
      self.data.sensorIn.EcgIn.data.N_ecg_in[ii] = n_ecg[ii];
      self.data.sensorIn.StatusIn.iagain[ii]       = iagain[ii];
    self.data.sensorIn.RespIn.data.resp_in       = c_void_p(addressof(resp))
    self.data.sensorIn.RespIn.data.N_resp_in     = n_resp;
    self.data.sensorIn.AccelIn.data.accel_in[0]   = c_void_p(addressof(accel[0]))
    self.data.sensorIn.AccelIn.data.accel_in[1]   = c_void_p(addressof(accel[1]))
    self.data.sensorIn.AccelIn.data.accel_in[2]   = c_void_p(addressof(accel[2]))
    self.data.sensorIn.AccelIn.data.N_accel_in[0] = n_accel;
    self.data.sensorIn.AccelIn.data.N_accel_in[1] = n_accel;
    self.data.sensorIn.AccelIn.data.N_accel_in[2] = n_accel;
    self.data.sensorIn.TempIn.data.temp_in        = c_void_p(addressof(temp))
    self.data.sensorIn.TempIn.data.N_temp_in      = n_temp
                                   
    #mapping:Patch is sending [LA,RA,LL,V1,RL]
    mappingkey = ['LA','RA','LL','V1','RL','V2','V3','V4','V5','V6','T1','T2','LU','LD','RD','RU']
    leadoffmapping = dict(list(zip(mappingkey, leadoffval)))
 
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_LA] = leadoffmapping['LA']     #ELECTRODE_LA 
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_RA] = leadoffmapping['RA']     #ELECTRODE_RA
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_LL] = leadoffmapping['LL']     #ELECTRODE_LL
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_V1] = leadoffmapping['V1']     #ELECTRODE_V1
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_RL] = leadoffmapping['RL']     #ELECTRODE_RL
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_V2] = leadoffmapping['V2']     #ELECTRODE_V2
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_V3] = leadoffmapping['V3']     #ELECTRODE_V3
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_V4] = leadoffmapping['V4']     #ELECTRODE_V4
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_V5] = leadoffmapping['V5']     #ELECTRODE_V5
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_V6] = leadoffmapping['V6']     #ELECTRODE_V6
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_T1] = leadoffmapping['T1']     #ELECTRODE_T1
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_T2] = leadoffmapping['T2']     #ELECTRODE_T2
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_LU] = leadoffmapping['LU']     #ELECTRODE_LU
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_LD] = leadoffmapping['LD']     #ELECTRODE_LD
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_RD] = leadoffmapping['RD']     #ELECTRODE_RD
    self.data.sensorIn.StatusIn.electrodeoff[ecgElectrodeDef.ELECTRODE_RU] = leadoffmapping['RU']     #ELECTRODE_RU

  def input_config_mapping(self,Config):
    #EcgIn.config
    self.data.sensorIn.EcgIn.config = ecgconfig_parsing(Config)
    #RespIn.config
    self.data.sensorIn.RespIn.config = resp_parsing(Config)
    #AccelIn.config
    if("AccelCalib" in list(Config["SensorCalibration"].keys())):
      self.data.sensorIn.AccelIn.config.accel_code_per_g      = Config["SensorCalibration"]["AccelCalib"][0]
      self.data.sensorIn.AccelIn.config.spacing               = 25 #TODO:Config["SensorCalibration"]["AccelCalib"][1]
    else:
      print("Warning :relaylib version <= 3.0.8")
    #TempIn.config
    self.data.sensorIn.TempIn.config = temp_param_parsing(Config)
    #state.config
    self.state.config.dyniagainEn = dyngain_param_parsing(Config)
    self.state.config.resetEn     = 0
    self.state.config.wiring      = wiring_info_parsing(Config)
    self.state.config.filterType  = filtertype_parsing(Config)
    self.state.config.RR_type     = rr_type_parsing(Config)
    self.state.config.hrconfig    = hr_type_parsing(Config)
    self.state.config.RespArtifactRemovalType = respartifactremoval_type_parsing(Config)
    self.state.config.edrFSType = edr_fs_type_parsing(Config)

  def sensor_proc_get_waveformparams(self,Config):
    sigparams = []
    if(self.state.config.dyniagainEn):
      ecgcodepermv = 200 #ECG_CODE_PER_MV TODO get from sensordata->sensorOut.EcgOut.config.ecg_out_code_per_mV
      respcodepermv = 1600 #TTI_CODE_PER_OHM TODO get from sensordata->sensorOut.RespOut.config.resp_out_code_per_ohm
    else:
      ecgcodepermv = self.data.sensorIn.EcgIn.config.ecg_in_code_per_mV[0]
      respcodepermv = self.data.sensorIn.RespIn.config.resp_in_code_per_ohm
    for i in self.ecgmap:
      if('NA' not in i):
        sigparams.append([i,int(self.data.sensorIn.EcgIn.config.spacing),ecgcodepermv,'mV'])
    sigparams.append(['HR',65536,1,'BPM'])
    for i in range(8):
      if(self.state.config.wiring[i][0] == 10 or self.state.config.wiring[i][0] == 11):
        sigparams.append(['RESP_OUT',int(self.data.sensorIn.RespIn.config.spacing),respcodepermv,'Ohm'])
        sigparams.append(['RR_OUT', int(self.data.sensorIn.RespIn.config.spacing),1,'BrPM'])
        sigparams.append(['Temperature',1e6,(self.data.sensorOut.TempOut.config.N_codes_per_degree),'degC'])
        sigparams.append(['ACCEL_OUT_X',40000, Config['SensorCalibration']['AccelCalib'][0],'g'])
        sigparams.append(['ACCEL_OUT_Y',40000, Config['SensorCalibration']['AccelCalib'][0],'g'])
        sigparams.append(['ACCEL_OUT_Z',40000, Config['SensorCalibration']['AccelCalib'][0],'g'])
        sigparams.append(['POSTURE',1e6, 1,'code'])
        sigparams.append(['ACTIVITY',1e6, 1,'code'])
    return sigparams

  def sensor_proc_init(self):
    cfun.sensor_proc_init.restype  = None
    cfun.sensor_proc_init.argtypes = [POINTER(SensorStateDef), POINTER(SensorDataDef)]
    cfun.sensor_proc_init(byref(self.state), byref(self.data))

  def sensor_proc_lib_version(self):
    cfun.sensor_proc_version.restype  = c_uint32
    val = cfun.sensor_proc_version()
    return int((val>>16)&0xFF), int((val>>8)&0xFF), int((val)&0xFF)

  def sensor_proc_config(self, Conf):
    ##updating configuration based on received config packet
    self.input_config_mapping(Conf)

    cfun.sensor_config_update.restype  = None
    cfun.sensor_config_update.argtypes = [POINTER(SensorStateDef), POINTER(RespInConfDef), POINTER(EcgInConfDef), POINTER(TempInConfDef)]
    cfun.sensor_config_update(byref(self.state), byref(self.data.sensorIn.RespIn.config), byref(self.data.sensorIn.EcgIn.config), byref(self.data.sensorIn.TempIn.config))
    ecg_out_map  = []
    for i in range(MAX_ECG_LEADS):
      ecg_out_map.append(self.state.EcgleadState.derived_lead_key_text[i][0:30].split(b'\0')[0])
    self.ecgmap  = ecg_out_map

  def restore_state(self,Str_to_Restore,RestoredStruct):
    import ctypes
    ctypes.memmove(ctypes.addressof(RestoredStruct),Str_to_Restore,ctypes.sizeof(RestoredStruct))
  
  def save_state(self,state):
    import ctypes
    save_data = ctypes.string_at(ctypes.addressof(state),ctypes.sizeof(state))
    return save_data

  def GetState(self):
    byte_arr = self.save_state(self.state)
    return byte_arr;

  def PutState(self,byte_arr) :
    self.restore_state(byte_arr,self.state)

  def sensor_proc(self, dataInDict):
    ecg_data,n_ecg,resp,n_resp,accel,n_accel,temp,n_temp,iagain,leadoffval = self.datain_parsing(dataInDict)
    self.input_data_mapping(ecg_data,n_ecg,resp,n_resp,accel,n_accel,temp,n_temp,iagain,leadoffval)
                                                               
    cfun.sensor_proc.restype  = None
    cfun.sensor_proc.argtypes = [POINTER(SensorDataDef),POINTER(SensorStateDef)]
    cfun.sensor_proc(byref(self.data),byref(self.state))

    ecgout = { self.ecgmap[i] : self.ecgout[i][0:self.data.sensorOut.EcgOut.data.N_ecg_out[i]] for i in range(len(self.ecgmap))}
    rrout = {"RR_TTI"  : self.state.RRCombineState.KalmanRRTTIState.rate[0:self.data.sensorOut.RespOut.data.N_resp_out],
             "RR_EDR"  : self.state.RRCombineState.KalmanRREDRState.rate[0:self.data.sensorOut.RespOut.data.N_edr_out],
             "RR_FUSED": self.state.RRCombineState.KalmanRRCombineState.rate[0:self.state.RRCombineState.N_rate_avg]
            }

    dataOut = {
                   'HR'              : self.hr_out[0:self.data.sensorOut.HrOut.data.N_heart_rate_bpm],
                   'HR_MAP'          : self.data.sensorOut.HrOut.config.hr_out_mapping,
                   'ECG_CODE_PER_MV' : self.data.sensorOut.EcgOut.config.ecg_out_code_per_mV[0],
                   'RESP_CODE_PER_OHM': self.data.sensorOut.RespOut.config.resp_out_code_per_ohm,
                   'TEMP_CODE_PER_DEG': self.data.sensorOut.TempOut.config.N_codes_per_degree,
                   'RR_OUT'          : self.resp_rate[0:self.data.sensorOut.RrOut.data.N_resp_rate_brpm],
                   'RR_MAP'          : self.data.sensorOut.RrOut.config.rr_out_mapping,
                   'RESP_OUT'        : self.respout[0:self.data.sensorOut.RespOut.data.N_resp_out],
                   'EDR_OUT'         : self.edr_out[0:self.data.sensorOut.RespOut.data.N_edr_out],
		   'BEAT_DELAY'      : self.beat_delay[0:self.data.sensorOut.SignalparamsOut.data.N_beat_delay],
		   'ACCEL_OUT_X'     : self.accel_x[0:self.data.sensorOut.AccelOut.data.N_accel_out[0]],
		   'ACCEL_OUT_Y'     : self.accel_y[0:self.data.sensorOut.AccelOut.data.N_accel_out[1]],
		   'ACCEL_OUT_Z'     : self.accel_z[0:self.data.sensorOut.AccelOut.data.N_accel_out[2]],
                   'Temperature'     : self.tempout[0:self.data.sensorOut.TempOut.data.N_temp_out],
                   'POSTURE'         : self.posture_out[0:self.data.sensorOut.AccelParamsOut.data.N_accelparams_out],
                   'ACTIVITY'        : self.activity_out[0:self.data.sensorOut.AccelParamsOut.data.N_accelparams_out],
              }
    dataOut.update(ecgout)
    dataOut.update(rrout)
    return dataOut

if __name__== "__main__":
  import json
  f = open('./Broadcast.json')
  #f = open('/home/amjith/Downloads/Broadcast.json')
  broadcast_pkt = json.load(f)
  f.close()
  f = open('Config.json')
  config = json.load(f)
  f.close()


  broadcast_pkt.update(config)
  p = SensorProc(broadcast_pkt)
  waveparams = p.sensor_proc_get_waveformparams(broadcast_pkt) 
  print(waveparams)
  f = open('./dataIn.json')
  while True:
    line = f.readline()
    if line == "":
      break
    data_pkt = json.loads(line)
    y = p.sensor_proc(data_pkt)
    print(("output dict", y))
  f.close()
  

