from ctypes import *
import sys

from . import common_sp as common
from . import leaddefines as ld_header
from . import filterdefines as filt_hdr

RRBUFLEN                = 8
BEAT_QUE_LENGTH		= 10
ALEDEL			= 16
ALEFILTLEN		= 256
RRHT_HFIRL		= 127
RRHT_ACCUMDEL		= 2
RRHT_ACCUMLEN		= 128
SAMPLE_RATE 	        = common.ECG_FS
MS_PER_SAMPLE	        = 1000.0/SAMPLE_RATE
MS10		        = int(10/ MS_PER_SAMPLE + 0.5)
MS25		        = int(25/MS_PER_SAMPLE + 0.5)
MS80		        = int(80/MS_PER_SAMPLE + 0.5)
MS85		        = int(85/MS_PER_SAMPLE + 0.5)
MS100		        = int(100/MS_PER_SAMPLE + 0.5)
MS125		        = int(125/MS_PER_SAMPLE + 0.5)
MS160		        = int(160/MS_PER_SAMPLE + 0.5)
MS1500		        = int(1500/MS_PER_SAMPLE+ 0.5)
FIROBF_NTAPS		= 31
FIRLPF_NTAPS       = 31
LPBUFFER_LGTH 		= int(2*MS25)
DERIV_LENGTH		= MS10
WINDOW_WIDTH		= MS80
HPBUFFER_LGTH_8HZ 	= MS85
HPBUFFER_LGTH_6HZ	= MS125
PRE_BLANK 		= MS160
WIDE_BPF_EN     	= 1
if(WIDE_BPF_EN):
	HPBUFFER_LGTH 	= HPBUFFER_LGTH_8HZ
else:
	HPBUFFER_LGTH 	= HPBUFFER_LGTH_6HZ
FILTER_DELAY_NARROW 	= int((DERIV_LENGTH/2.0) + (LPBUFFER_LGTH/2.0 - 1) + ((HPBUFFER_LGTH-1)/2.0) + PRE_BLANK)
FILTER_DELAY_WIDE 	= int((DERIV_LENGTH/2.0) + ((FIRLPF_NTAPS-1)/2.0) + ((HPBUFFER_LGTH-1)/2.0) + PRE_BLANK)
if(WIDE_BPF_EN):
	FILTER_DELAY	= FILTER_DELAY_WIDE 
else:
	FILTER_DELAY	= FILTER_DELAY_NARROW

OBPF_DELAY		= WINDOW_WIDTH + FILTER_DELAY - ((FIROBF_NTAPS-1)//2) + MS125
BPF_DELAY		= WINDOW_WIDTH + FILTER_DELAY - int((((FIRLPF_NTAPS-1)/2.0) + ((HPBUFFER_LGTH-1)/2.0))) + MS125
UNF_DELAY		= WINDOW_WIDTH + FILTER_DELAY + MS125 - PRE_BLANK
DER_DELAY		= WINDOW_WIDTH + FILTER_DELAY + MS100
NB_LENGTH		= MS1500
DM_BUFFER_LENGTH	= 180
MAXTYPES		= 8
BEAT_SAMPLE_RATE_FACTOR	= 2
BEAT_SAMPLE_RATE	= common.ECG_FS/float(BEAT_SAMPLE_RATE_FACTOR)
BEAT_MS1000		= int(BEAT_SAMPLE_RATE + 0.5)
BEATLGTH		= BEAT_MS1000
RBB_LENGTH		= 8
ECG_BUFFER_LENGTH       = 1000
MAX_KALMAN_ORDER        = 3


PL_NOISE_BUF_LEN  = int(common.ECG_FS + 0.5)


beat_datatype    = c_int16 * common.MAX_ECG_SAMP
hrOut_datatype   = c_int16 * common.MAX_ECG_SAMP
lead_index_datatype = c_int8 * ld_header.MAX_POSSIBLE_ECG_LEADS
lead_type_datatype = c_uint8

class hrEstDef(common.CtypesEnum):
    DISABLE_HR    = 0
    HR_EST_LEAD_A = 1
    HR_EST_LEAD_B = 2
    HR_EST_LEAD_C = 3
    HR_EST_LEAD_D = 4
    HR_EST_LEAD_E = 5
    HR_EST_COMBINED = 6
    HR_EST_LEAD_1 = 7
    HR_EST_LEAD_2 = 8
    HR_EST_LEAD_3 = 9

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
                  ("N", c_uint8)
               ]
class fEstAccumDef(Structure):
    _fields_ = [
                  ("xid", (c_float * (RRHT_ACCUMDEL + RRHT_ACCUMLEN))),
                  ("xqd", (c_float * (RRHT_ACCUMDEL + RRHT_ACCUMLEN)))
               ]
class fEstDef(Structure):
    _fields_ = [
                  ("sampCnt", c_int),
                  ("rate", c_float * common.MAX_RESP_SAMP),
                  ("stateALE", fEstALEDef),
                  ("stateHT", HTDef),
                  ("stateAccum", fEstAccumDef),
               ]
class kalmanRRDef(Structure):
    _fields_ = [
                  ("kalman_type", c_int),
                  ("invalid", c_float),
                  ("bypass_invalid", c_bool),
                  ("xhatkm1Prev", c_float * MAX_KALMAN_ORDER),
                  ("Pkm1Prev", (c_float * MAX_KALMAN_ORDER) * MAX_KALMAN_ORDER),
                  ("rate", c_float * common.MAX_RESP_SAMP),
                  ("resv", c_float * common.MAX_RESP_SAMP),
                  ("sigma", c_float * common.MAX_RESP_SAMP),
               ]
class ClassifyDef(Structure):
    _fields_ = [
                  ("DomType", c_int),
                  ("RecentRRs", c_int * 8),
                  ("RecentTypes", c_int * 8),
                  ("morphType", c_int),
                  ("runCount", c_int),
                  ("lastIsoLevel", c_int),
                  ("lastRhythmClass", c_int),
                  ("lastBeatWasNew", c_int),
                  ("NewDom", c_int),
                  ("DomRhythm", c_int),
                  ("DMBeatTypes", c_int * DM_BUFFER_LENGTH),
                  ("DMBeatClasses", c_int * DM_BUFFER_LENGTH),
                  ("DMBeatRhythms", c_int * DM_BUFFER_LENGTH),
                  ("DMNormCounts", c_int * 8),
                  ("DMBeatCounts", c_int * 8),
                  ("DMIrregCount", c_int),
                  ("brIndex", c_int),
                  ("hfNoise", c_int),
                  ("MInew", c_double),
                  ("PostClass", (c_int * 8) * MAXTYPES),
                  ("PCInitCount", c_int),
                  ("PCRhythm", (c_int * 8) * MAXTYPES),
                  ("lastRC", c_int),
                  ("lastWidth", c_int),
                  ("lastMI2", c_double),
                  ("BeatTemplates", (c_int * BEATLGTH) * MAXTYPES),
                  ("BeatCounts", c_int * MAXTYPES),
                  ("BeatWidths", c_int * MAXTYPES),
                  ("BeatClassifications", c_int * MAXTYPES),
                  ("BeatBegins", c_int * MAXTYPES),
                  ("BeatEnds", c_int * MAXTYPES),
                  ("BeatsSinceLastMatch", c_int * MAXTYPES),
                  ("BeatAmps", c_int * MAXTYPES),
                  ("BeatCenters", c_int * MAXTYPES),
                  ("MIs", (c_double * 8) * MAXTYPES),
                  ("TypeCount", c_int),
                  ("RRBuffer", c_int * RBB_LENGTH),
                  ("RRTypes", c_int * RBB_LENGTH),
                  ("BeatCount", c_int),
                  ("ClassifyState", c_int),
                  ("BigeminyFlag", c_int),
               ]
class NoiseChkDef(Structure):
    _fields_ = [
                  ("NoiseBuffer", c_int * NB_LENGTH),
                  ("NBPtr", c_int),
                  ("NoiseEstimate", c_int),
               ]
class QRSDetLPFDef(Structure):
    _fields_ = [
                  ("y1", c_long),
                  ("y2", c_long),
                  ("data", c_int * LPBUFFER_LGTH),
                  ("ptr", c_int),
               ]
class QRSDetFIRLPFDef(Structure):
    _fields_ = [
                  ("data", c_int * FIRLPF_NTAPS),
                  ("ptr", c_int),
               ]
class QRSDetFIROBFDef(Structure):
    _fields_ = [
                  ("data", c_int * FIRLPF_NTAPS),
                  ("ptr", c_int),
               ]
class QRSDetHPFDef(Structure):
    _fields_ = [
                  ("y", c_long),
                  ("data", c_int * HPBUFFER_LGTH),
                  ("ptr", c_int),
               ]
class QRSDetDRVDef(Structure):
    _fields_ = [
                  ("derBuff", c_int * DERIV_LENGTH),
                  ("derI", c_int),
               ]
class QRSDetAVGDef(Structure):
    _fields_ = [
                  ("sum", c_long),
                  ("data", c_int * WINDOW_WIDTH),
                  ("ptr", c_int),
               ]
class QRSDetDef(Structure):
    _fields_ = [
                  ("qrsdelay", c_int),
                  ("foundqrs", c_int),
                  ("det_thresh", c_int),
                  ("qpkcnt", c_int),
                  ("qrsbuf", c_int * 8),
                  ("noise", c_int * 8),
                  ("rrbuf", c_int * 8),
                  ("rsetBuff", c_int * 8),
                  ("rsetCount", c_int),
                  ("nmean", c_int),
                  ("qmean", c_int),
                  ("rrmean", c_int),
                  ("count", c_int),
                  ("sbpeak", c_int),
                  ("sbloc", c_int),
                  ("sbcount", c_int),
                  ("sbpeakcnt", c_int),
                  ("sbIsLowWidthPeak", c_int),
                  ("maxder", c_int),
                  ("lastmax", c_int),
                  ("initBlank", c_int),
                  ("initMax", c_int),
                  ("preBlankCnt", c_int),
                  ("tempPeak", c_int),
                  ("stcpktloss", c_int),
                  ("fltrblnk", c_int),
                  ("initBlnk", c_int),
                  ("noBLSCheck", c_int),
                  ("fdatum", c_int),
                  ("fdatum_deriv", c_int),
                  ("max", c_int),
                  ("timeSinceMax", c_int),
                  ("lastDatum", c_int),
                  ("PeakAmp", c_int),
                  ("isLowWidthPeak", c_int),
                  ("bpfout", c_int),
                  ("obpfout", c_int),
                  ("OBPFbuf", c_int * OBPF_DELAY),
                  ("OBPFptr", c_int),
                  ("BPFbuf", c_int * BPF_DELAY),
                  ("BPFptr", c_int),
                  ("UNFbuf", c_int * UNF_DELAY),
                  ("UNFptr", c_int),
                  ("DDBuffer", c_int * DER_DELAY),
                  ("DDPtr", c_int),
                  ("Dly", c_int),
                  ("min_peak_amp_inst", c_int),
                  ("reject_low_amp_qrs", c_int8),
                  ("reject_high_amp_qrs", c_int8),
                  ("qrsampthr_low", c_int),
                  ("qrsampthr_high", c_int),
                  ("stateLPF", QRSDetLPFDef),
                  ("stateFIRLPF", QRSDetFIRLPFDef),
                  ("stateFIROBF", QRSDetFIROBFDef),
                  ("stateHPF2", QRSDetHPFDef),
                  ("stateDRV1", QRSDetDRVDef),
                  ("stateDRV2", QRSDetDRVDef),
                  ("stateAVG", QRSDetAVGDef),
               ]
class HRAVGDef(Structure):
    _fields_ = [
                  ("cnt_after_RR_int", c_int),
                  ("valid_RR_cnt", c_int),
                  ("state_hrout", c_int),
                  ("initcnt", c_int),
                  ("hr_settling_to_valid_cnt_thr", c_int8),
                  ("hr_invalid_to_valid_cnt_thr", c_int8),
                  ("hr_avg", c_float),
                  ("stateKalman", kalmanRRDef),
               ]
class BDACDef(Structure):
    _fields_ = [
                  ("beatType", c_int),
                  ("beatMatch", c_int),
                  ("qrsdelay", c_int),
                  ("beatdelay", c_int),
                  ("ECGBuffer", c_int * ECG_BUFFER_LENGTH),
                  ("ECGBufferIndex", c_int),
                  ("BeatBuffer", c_int * BEATLGTH),
                  ("BeatQue", c_int * BEAT_QUE_LENGTH),
                  ("BeatQueCount", c_int),
                  ("RRCount", c_int),
                  ("InitBeatFlag", c_int),
                  ("stateQRSDet", QRSDetDef),
                  ("stateNoiseChk", NoiseChkDef),
                  ("stateClassify", ClassifyDef),
               ]
class ecgPLNoisePowerEstDef(Structure):
    _fields_ = [
                  ("stateNF", filt_hdr.ecgiirnfTypeDef),
                  ("buf", PL_NOISE_BUF_LEN*c_int),
               ]
class HeartRateDef(Structure):
    _fields_ = [
                  ("smpCnt", c_int),
                  ("get_RtoR_on_next_qrs", c_int),
                  ("prevQRSLoc", c_int),
                  ("RRInt", c_float),
                  ("beatdelay", c_int),
                  ("ds_cnt", c_int),
                  ("hr_out", c_int),
                  ("in_d", c_int),
                  ("MIold", c_double),
                  ("RR_confidence_idx", c_double),
                  ("RRcnt", c_int),
                  ("RRBuf", c_int * RRBUFLEN),
                  ("RRvaridx", c_float),
                  ("statePLNoiseEst50Hz", ecgPLNoisePowerEstDef),
                  ("statePLNoiseEst60Hz", ecgPLNoisePowerEstDef),
                  ("stateBDAC", BDACDef),
                  ("stateHRAVG", HRAVGDef),
               ]
class HeartRateCombineDef(Structure):
    _fields_ = [
                  ("hr_est_type", c_int8),
                  ("hrest_lead_index", c_int8 * common.MAX_ECG_LEADS),
                  ("hrest_lead_mapping", c_int8 * common.MAX_ECG_LEADS),
                  ("hrest_combine_lead_cnt", c_uint8),
                  ("ecg_ds_cnt", c_uint8),
                  ("ecg_start_cnt", c_uint8),
                  ("HR", HeartRateDef * common.MAX_ECG_LEADS),
                  ("HR_Comb", HeartRateDef),

               ]
class HRInConfig(Structure):
    _fields_ = [
                  ("hrest_type", c_int),
                  ("hrFS_type", c_int),
               ]

def hr_type_parsing(config):
    hrconfig = HRInConfig(0,0)
    if('HREstimationLead' in list(config['ConfigurationParams'].keys())):    
       if(config['ConfigurationParams']['HREstimationLead'] == "Disable"):
           hrconfig.hrest_type = hrEstDef.DISABLE_HR
       elif(config['ConfigurationParams']['HREstimationLead'] == "ECG_LEAD_A"):
           hrconfig.hrest_type = hrEstDef.HR_EST_LEAD_A
       elif(config['ConfigurationParams']['HREstimationLead'] == "ECG_LEAD_B"):
           hrconfig.hrest_type = hrEstDef.HR_EST_LEAD_B
       elif(config['ConfigurationParams']['HREstimationLead'] == "ECG_LEAD_C"):
           hrconfig.hrest_type = hrEstDef.HR_EST_LEAD_C
       elif(config['ConfigurationParams']['HREstimationLead'] == "ECG_LEAD_D"):
           hrconfig.hrest_type = hrEstDef.HR_EST_LEAD_D
       elif(config['ConfigurationParams']['HREstimationLead'] == "ECG_LEAD_E"):
           hrconfig.hrest_type = hrEstDef.HR_EST_LEAD_E
       elif(config['ConfigurationParams']['HREstimationLead'] == "ECG_LEAD_1"):
           hrconfig.hrest_type = hrEstDef.HR_EST_LEAD_1
       elif(config['ConfigurationParams']['HREstimationLead'] == "ECG_LEAD_2"):
           hrconfig.hrest_type = hrEstDef.HR_EST_LEAD_2
       elif(config['ConfigurationParams']['HREstimationLead'] == "ECG_LEAD_3"):
           hrconfig.hrest_type = hrEstDef.HR_EST_LEAD_3
       elif(config['ConfigurationParams']['HREstimationLead'] == "combined"):
           hrconfig.hrest_type = hrEstDef.HR_EST_COMBINED
   
    if(config['ConfigurePatch']['ECGChSps'][0] == 32):		# Assumption : Only first channel's sampling rate is checked and used
        hrconfig.hrFS_type = common.FSTypeDef.FS_TYPE_244SPS	# ECGChSps of 32 means sampling rate is 244 sps
    elif(config['ConfigurePatch']['ECGChSps'][0] == 8):		# ECGChSps of 8 means sampling rate is 976 sps
        hrconfig.hrFS_type = common.FSTypeDef.FS_TYPE_976SPS
    else :
        print("Invalid Sampling rate")				# Only sampling rate of 244 sps and 976 sps are currently supported

    return hrconfig

