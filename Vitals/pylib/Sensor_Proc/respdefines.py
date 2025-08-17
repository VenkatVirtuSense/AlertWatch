from ctypes import *
import sys

from . import common_sp as common
from . import filterdefines as filt_hdr
from . import hrdefines as hr_hdr

APNEADETLEN          = 128
RRHT_ACCUMDEL        = 2
RRHT_ACCUMLEN        = 128
ALEDEL               = 16
ALEFILTLEN           = 256
RRHT_HFIRL           = 127
BUFFER_SIZE_SQITONE  = 144
FSST_NWIN            = 97
FSST_DWNSMPL         = 2
FSST_LATENCY         = (FSST_NWIN*FSST_DWNSMPL)
RATE_MEDFLT_LEN      = 5
RESP_N_AVG_HPF       = 16
N_RISE_HOLD          = 1
RESP_FILTER_HT_HFIRL = 31
RESP_SWT_NTAP        = 2
RESP_SWT_LEVEL       = 5
RESP_SWT_DELAY       = ((RESP_SWT_NTAP-1) * ((1<<RESP_SWT_LEVEL)-1))
MAX_MDET_DELAY       = (((RESP_FILTER_HT_HFIRL-1)//2) + RESP_N_AVG_HPF + N_RISE_HOLD-1 + (RESP_SWT_DELAY//2) +1)
MAXSBDELAY           = 250
KSQIWINDOWWIDTH      = 1221
ECG_SQIBUFLEN        = (MAXSBDELAY + KSQIWINDOWWIDTH)
SAMPTHREESEC         = 47
EDROUT_BUFLEN        = (SAMPTHREESEC+common.MAX_RESP_SAMP)
LPFNTAP              = 200
RS_AMP_MEMLEN        = 20
EDR_ECG_MEMLEN       = 800
RR_TTI_EDR_DELAY     = 0 #((RESP_DEMOD_DELAY + RESP_INIT_WAIT_TIME + (RESP_N_AVG_HPF/2)) - (SAMPTHREESEC+ (LPFNTAP/(16*2))))

MAX_BUF_LEN          = 230

def resp_parsing(stateConf):
  respparams   = common.RespInConfDef()
  respparams.spacing                 = 65536 #TODO: get from TLV
  respparams.resp1ohm_low            = stateConf['SensorCalibration']['Resp1Ohm'][0]
  respparams.resp1ohm_high           = stateConf['SensorCalibration']['Resp1Ohm'][1]
  respparams.RespirationCH           = 1 #stateConf['Capability']['RespSuportedCh'] TODO:tlv doesn't have this para
  if("RespCodePerohm" in list(stateConf["SensorCalibration"].keys())):
    respparams.resp_in_code_per_ohm    = stateConf["SensorCalibration"]["RespCodePerohm"]
  else:
    print("Warning :relaylib version <= 3.0.8")
  return respparams

class resprateTypeDef(common.CtypesEnum):
	RR_DISABLE = 0
	RR_FUSED = 1
	RR_TTI = 2
	RR_EDR = 3

class respArtifactRemovalTypeDef(common.CtypesEnum):
	RESP_ARTIFACT_REMOVAL_DISABLE = 0
	RESP_ARTIFACT_REMOVAL_ENABLE = 1

class apneaDetDef(Structure):
    _fields_ = [
                  ("in_d", c_float * APNEADETLEN),
                  ("apneadet", c_bool),
                  ("sigpower", c_float),
                  ("apneadetthr", c_float),
                  ("apnea_cnt", c_uint16),
               ]

class fEstAccumDef(Structure):
    _fields_ = [
                  ("xid", c_float * (RRHT_ACCUMDEL + RRHT_ACCUMLEN)),
                  ("xqd", c_float * (RRHT_ACCUMDEL + RRHT_ACCUMLEN)),
               ]

class fEstALEDef(Structure):
    _fields_ = [
                  ("in_accum", c_float),
                  ("in_d", c_float * ALEDEL),
                  ("X", c_float * ALEFILTLEN),
                  ("W", c_float * ALEFILTLEN),
                  ("out", c_float * common.MAX_RESP_SAMP),
               ]
class HTDef(Structure):
    _fields_ = [
                  ("xn", c_float * RRHT_HFIRL),
                  ("N", c_uint8),
               ]
class fEstDef(Structure):
    _fields_ = [
                  ("sampCnt", c_int),
                  ("rate", c_float * common.MAX_RESP_SAMP),
                  ("stateALE", fEstALEDef),
                  ("stateHT", HTDef),
                  ("stateAccum", fEstAccumDef),
               ]
class toneSQIDef(Structure):
    _fields_ = [
                  ("inRePrev", c_float * BUFFER_SIZE_SQITONE),
                  ("inImPrev", c_float * BUFFER_SIZE_SQITONE),
                  ("sn", c_float * common.MAX_RESP_SAMP),
                  ("stateHT", HTDef),
               ]
class TTIRateEstDef(Structure):
    _fields_ = [
                  ("stateSQI", toneSQIDef),
                  ("statefEst", fEstDef),
                  ("stateApnea", apneaDetDef),
               ]
class stftDef(Structure):
    _fields_ = [
                  ("cnt", c_int16),
               ]

class medfltDef(Structure):
    _fields_ = [
                  ("rate_d", c_float * RATE_MEDFLT_LEN),
                  ("sqi_d", c_float * RATE_MEDFLT_LEN),
               ]

class fsstDef(Structure):
    _fields_ = [
		  ("baseline_rem_en", c_uint8),
                  ("xnbuf", c_double * FSST_NWIN),
		  ("rateest", c_float),
		  ("tsqiest", c_float),
		  ("rsqiest", c_float),
		  ("sqischeme", c_uint8),
                  ("statewin", stftDef),
                  ("statedwin", stftDef),
                  ("sigPwrThrLow", c_double),
                  ("sigPwrThrHigh", c_double),
               ]
class fsstDSDef(Structure):
    _fields_ = [
                  ("cnt", c_int),
               ]

class fsstMWAVGDef(Structure):
    _fields_ = [
                  ("x_buf", c_float * FSST_LATENCY),
               ]

class validampDef(Structure):
    _fields_ = [
                  ("currentState", c_int),
               ]

class respLeadType(Structure):
    _fields_ = [
                  ("respch_P", c_uint8),
                  ("respch_M", c_uint8),
               ]


class EDRSAMPCHKDef(Structure):
    _fields_ = [
                  ("stateEDRBLANK", c_int),
               ]


class TTIHRCompDef(Structure):
    _fields_ = [
                  ("stateTTIValid", c_int),
               ]


class rateSelectDef(Structure):
    _fields_ = [
                  ("rate_diff_thr", c_float),
                  ("baseline_en_sqi_high", c_float),
                  ("baseline_en_sqi_low", c_float),
                  ("baseline_rem_state", c_int),
                  ("stateValidAmp", validampDef),
               ]



class fsstRateEstDef(Structure):
    _fields_ = [
                  ("stateDS", fsstDSDef),
                  ("stateWSQIAVG", fsstMWAVGDef),
                  ("stateOUTSQIAVG", fsstMWAVGDef),
                  ("stateFSST_baseline_rem_dis", fsstDef),
                  ("stateFSST_baseline_rem_en", fsstDef),
                  ("stateMedFlt", medfltDef),
                  ("stateRateSelection", rateSelectDef),
                  ("rateest", c_float),
                  ("tsqiest", c_float),
                  ("rsqiest", c_float),
                  ("rate", c_float * common.MAX_RESP_SAMP),
                  ("ratesqi", c_float * common.MAX_RESP_SAMP),
               ]
class resp_hpfthrTypeDef(Structure):
    _fields_ = [
                  ("peak_det_cnt", c_uint8),
                  ("pow_diff_rise_thr", c_float),
                  ("init_wait_time", c_uint16),
                  ("pow_max_thr", c_float),
                  ("pow_min_thr", c_float),
                  ("blank", c_uint8 * common.MAX_RESP_SAMP),
                  ("Nsamples", c_uint16),
                  ("pow_avg_ref", c_float),
                  ("pow_avg", c_float * RESP_N_AVG_HPF),
                  ("in_buf", c_int32 * ((RESP_N_AVG_HPF+N_RISE_HOLD-1) * 2)),
                  ("no_motion_cnt", c_uint8),
                  ("mdet", c_uint8 * MAX_MDET_DELAY),
                  ("sqi", c_uint16 * ((2*MAX_MDET_DELAY) + (RESP_N_AVG_HPF//2))),
                  ("sqi_index", c_uint16),
                  ("hpf_state", c_int),
               ]
class resp_filterthrTypeDef(Structure):
    _fields_ = [
                  ("lpfthr", resp_hpfthrTypeDef),
                  ("hpfthr", resp_hpfthrTypeDef * RESP_SWT_LEVEL),
                  ("sqi", c_float * common.MAX_RESP_SAMP),
               ]
class resp_ArtifactRemovalTypeDef(Structure):
    _fields_ = [
                  ("xn_i", c_int32 * common.MAX_RESP_SAMP),
                  ("xn_q", c_int32 * common.MAX_RESP_SAMP),
                  ("stateHT", HTDef),
                  ("swt_i", filt_hdr.swtTypeDef),
                  ("swt_q", filt_hdr.swtTypeDef),
                  ("filtthr", resp_filterthrTypeDef),
                  ("pktlosscnt", c_int),
               ]
class OutlierDef(Structure):
    _fields_ = [
                  ("buf", c_int * MAX_BUF_LEN),
                  ("cnt", c_int),
                  ("thr1", c_float),
                  ("thr2", c_float),
                  ("min_amp_thr", c_float),
                  ("buf_len", c_int),
               ]
class respBaselineRemovalDef(Structure):
    _fields_ = [
                  ("KalmanHPFState", hr_hdr.kalmanRRDef),
               ]
class RRTTIFilterDef(Structure):
    _fields_ = [
                  ("out", c_float * common.MAX_RESP_SAMP),
                  ("out_int32", c_int32 * common.MAX_RESP_SAMP),
                  ("wsqi", c_float * common.MAX_RESP_SAMP),
                  ("RespArtifactRemovalType", c_int),
                  ("stateBaselineRemoval", respBaselineRemovalDef),
                  #("stateArtifactRemoval", resp_ArtifactRemovalTypeDef),
                  ("stateOutlier", OutlierDef),
	          ("outlier_sqi", c_float*common.MAX_RESP_SAMP),
               ]


class RREDRFilterDef(Structure):
    _fields_ = [
                  ("stateOutlier", OutlierDef),
	          ("outlier_sqi", c_float*common.MAX_RESP_SAMP),
               ]



class EDRRateEstDef(Structure):
    _fields_ = [
                  ("statefEst", fEstDef),
               ]

class rateOutputStateDef(Structure):
    _fields_ = [
                  ("current_state", c_int),
                  ("validvalcnt", c_int),
                  ("invalidvalcnt", c_int),
               ]

class ecgSQIDef(Structure):
    _fields_ = [
                  ("ecg_d", c_int * ECG_SQIBUFLEN),
                  ("dscnt", c_int),
                  ("wrptr", c_int),
                  ("rdptr", c_int),
                  ("kSQI", c_float),
                  ("SQI", c_float),
                  ("out", c_float * EDROUT_BUFLEN),
               ]
class edrDecimDef(Structure):
    _fields_ = [
                  ("in_d", c_float * LPFNTAP),
                  ("dscnt", c_uint),
                  ("initcnt", c_uint16),
               ]
class edrFiltDef(Structure):
    _fields_ = [
                  ("stateDecim", edrDecimDef),
                  ("stateKalmanHPF", hr_hdr.kalmanRRDef),
                  ("hpf_en", c_bool),
               ]

class rsaDef(Structure):
    _fields_ = [
                  ("stateIntp", c_int),
                  ("sampcnt", c_int),
                  ("qrsdel_d", c_int),
                  ("RRint_d", c_int),
                  ("out", c_float * EDROUT_BUFLEN),
                  ("wrptr", c_int),
                  ("rdptr", c_int),
                  ("currRSADelay", c_int),
                  ("stateFilt", edrFiltDef),
               ]

class edrDef(Structure):
    _fields_ = [
                  ("stateNF_50HZ",filt_hdr.ecgiirnfTypeDef),
                  ("stateNF_60HZ",filt_hdr.ecgiirnfTypeDef),
                  ("stateIntp", c_int),
                  ("sampcnt", c_int),
                  ("ecg_d", c_int * EDR_ECG_MEMLEN),
                  ("qrsdel_d", c_int),
                  ("out", c_float * EDROUT_BUFLEN),
                  ("RSest", c_int),
                  ("RSest_d", c_int),
                  ("QRSmean", c_float),
                  ("QRScnt", c_int),
                  ("wrptr", c_int),
                  ("rdptr", c_int),
                  ("max_rs_amp_thr", c_int),
                  ("currEDRDelay", c_int),
                  ("stateFilt", edrFiltDef),
                  ("ecg_start_cnt", c_int),
                  ("ecg_ds_cnt", c_int),
               ]
class RRTTIDef(Structure):
    _fields_ = [
                  ("RR_type", c_int),
                  ("stateFilter", RRTTIFilterDef),
                  ("stateRateEst", TTIRateEstDef),
                  ("stateFsstRateEst", fsstRateEstDef),
                  ("rate_est_type", c_int),
                  ("resp_out", c_float * common.MAX_RESP_SAMP),
                  ("rate_out", c_float * common.MAX_RESP_SAMP),
                  ("sqi_out", c_float * common.MAX_RESP_SAMP),
                  ("resp1ohm_low", c_uint16),
                  ("resp1ohm_high", c_uint16),
                  ("IAgain", c_uint8),
                  ("IAgainLow", c_uint8),
                  ("ch_idx", c_uint8),
                  ("adccode_per_ohm", c_uint16),
		  ("respLead", respLeadType),
               ]

class RREDRDef(Structure):
    _fields_ = [
                  ("stateEDR", edrDef),
                  ("stateRSA", rsaDef),
                  ("stateSQI", ecgSQIDef),
                  ("stateRateEst", EDRRateEstDef),
                  ("stateFsstRateEst", fsstRateEstDef),
                  ("stateRSAMWAVG", fsstMWAVGDef),
                  ("stateFilter", RREDRFilterDef),
                  ("rate_est_type", c_int),
                  ("N_edr", c_uint8),
                  ("cnt_rem", c_uint8),
                  ("edr_out", c_float * common.MAX_RESP_SAMP),
                  ("rsa_out", c_float * common.MAX_RESP_SAMP),
                  ("sn", c_float * common.MAX_RESP_SAMP),
                  ("resp_out", c_float * common.MAX_RESP_SAMP),
                  ("rate_out", c_float * common.MAX_RESP_SAMP),
                  ("sqi_out", c_float * common.MAX_RESP_SAMP),
                  ("rrint_avg", c_float * common.MAX_RESP_SAMP),
               ]

class RRCombineDef(Structure):
    _fields_ = [
                  ("KalmanRRTTIState", hr_hdr.kalmanRRDef),
                  ("KalmanRREDRLeadBState", hr_hdr.kalmanRRDef),
                  ("KalmanRREDRLeadCState", hr_hdr.kalmanRRDef),
                  ("KalmanRREDRState", hr_hdr.kalmanRRDef),
                  ("KalmanRRCombineState", hr_hdr.kalmanRRDef),
                  ("TTIRateOutState", rateOutputStateDef),
                  ("EDRRateOutLeadBState", rateOutputStateDef),
                  ("EDRRateOutLeadCState", rateOutputStateDef),
                  ("EDRRateOutState", rateOutputStateDef),
                  ("CombineRateOutState", rateOutputStateDef),
                  ("rate_tti_avg_out", c_float * common.MAX_RESP_SAMP),
                  ("rate_edr_B_avg_out", c_float * common.MAX_RESP_SAMP),
                  ("rate_edr_C_avg_out", c_float * common.MAX_RESP_SAMP),
                  ("rate_avg_out", c_float * common.MAX_RESP_SAMP),
                  ("N_rate_avg", c_uint8),
                  ("rr_tti_d", c_float * common.MAX_RESP_SAMP),
                  ("rr_edr_B_d", c_float * (common.MAX_RESP_SAMP + RR_TTI_EDR_DELAY)),
                  ("rr_edr_C_d", c_float * (common.MAX_RESP_SAMP + RR_TTI_EDR_DELAY)),
                  ("rn_tti_d", c_float * common.MAX_RESP_SAMP),
                  ("rn_edr_B_d", c_float * (common.MAX_RESP_SAMP + RR_TTI_EDR_DELAY)),
                  ("rn_edr_C_d", c_float * (common.MAX_RESP_SAMP + RR_TTI_EDR_DELAY)),
                  ("qn_tti_d", c_float * common.MAX_RESP_SAMP),
                  ("qn_edr_B_d", c_float * (common.MAX_RESP_SAMP + RR_TTI_EDR_DELAY)),
                  ("qn_edr_C_d", c_float * (common.MAX_RESP_SAMP + RR_TTI_EDR_DELAY)),
                  ("sqi_tti_d", c_float * common.MAX_RESP_SAMP),
                  ("rr_tti_avg_d", c_float * common.MAX_RESP_SAMP),
                  ("sqi_edr_B_d", c_float * (common.MAX_RESP_SAMP + RR_TTI_EDR_DELAY)),
                  ("sqi_edr_C_d", c_float * (common.MAX_RESP_SAMP + RR_TTI_EDR_DELAY)),
                  ("rrint_avg_d", c_float * (common.MAX_RESP_SAMP + RR_TTI_EDR_DELAY)),
                  ("wrptr1", c_uint16),
                  ("wrptr2", c_uint16),
                  ("rdptr1", c_uint16),
                  ("rdptr2", c_uint16),
                  ("N_tti_rem", c_uint8),
                  ("N_edr_rem", c_uint8),


                  ("stateTTIHRCOMP", TTIHRCompDef),

                  ("stateEDRSAMPCHK1", EDRSAMPCHKDef),
                  ("stateEDRSAMPCHK2", EDRSAMPCHKDef),
               ]

def respartifactremoval_type_parsing(config):
    respartifactremoval_type = respArtifactRemovalTypeDef.RESP_ARTIFACT_REMOVAL_DISABLE
    if('RespArtifactRemovalType' in list(config['ConfigurationParams'].keys())):
        if(config['ConfigurationParams']['RespArtifactRemovalType'] == "RESP_ARTIFACT_REMOVAL_DISABLE"):
            respartifactremoval_type = respArtifactRemovalTypeDef.RESP_ARTIFACT_REMOVAL_DISABLE
        elif(config['ConfigurationParams']['RespArtifactRemovalType'] == "RESP_ARTIFACT_REMOVAL_ENABLE"):
            respartifactremoval_type = respArtifactRemovalTypeDef.RESP_ARTIFACT_REMOVAL_ENABLE
    return respartifactremoval_type

def rr_type_parsing(config):
    rr_type = resprateTypeDef.RR_DISABLE
    if('RR_type' in list(config['ConfigurationParams'].keys())):
        if(config['ConfigurationParams']['RR_type'] == "RR_DISABLE"):
            rr_type = resprateTypeDef.RR_DISABLE
        elif(config['ConfigurationParams']['RR_type'] == "RR_TTI"):
            rr_type = resprateTypeDef.RR_TTI
        elif(config['ConfigurationParams']['RR_type'] == "RR_EDR"):
            rr_type = resprateTypeDef.RR_EDR
        elif(config['ConfigurationParams']['RR_type'] == "RR_FUSED"):
            rr_type = resprateTypeDef.RR_FUSED
    return rr_type

def edr_fs_type_parsing(config):
    edrfs = common.FSTypeDef.FS_TYPE_244SPS
    if(config['ConfigurePatch']['ECGChSps'][0] == 32):		# Assumption : Only first channel's sampling rate is checked and used
        edrfs = common.FSTypeDef.FS_TYPE_244SPS	# ECGChSps of 32 means sampling rate is 244 sps
    elif(config['ConfigurePatch']['ECGChSps'][0] == 8):		# ECGChSps of 8 means sampling rate is 976 sps
        edrfs = common.FSTypeDef.FS_TYPE_976SPS
    else :
        print("Invalid Sampling rate")				# Only sampling rate of 244 sps and 976 sps are currently supported
    return edrfs
