from ctypes import *
import sys

from . import common_sp as common

ECG_FIRLPF_NTAP    = 20
ECG_FIRLPF_NTAP2   = 80
NF_Len 	     = 587
NF_Len2      = 2345
Nb2	     = 86
L2           = 60
Nf2          = 201
ARRAY_SIZE1  = Nb2*L2 + 5
ARRAY_SIZE2  = Nf2+5
ARRAY_SIZE3  = ((Nb2*L2 + Nf2 - L2) //2) +5
MAX_BLOCK_SIZE	   = common.MAX_ECG_SAMP
MAX_SWT_NTAP       = 8
MAX_LEVEL          = 8
MAX_FILT_DELAY     = (MAX_SWT_NTAP + ((MAX_SWT_NTAP-1)*((1<<(MAX_LEVEL-1))-1)))
MAX_HPF_DELAY      = ((MAX_SWT_NTAP-1)* (1<<MAX_LEVEL))
N_AVG_LPF          = 32
DELAY 		   = 256
N1_HPF		   = 128
N_AVG_HPF          = 64
ECG_SWT_LEVEL      = 8

class ecgfilterTypeDef(common.CtypesEnum):
    BYPASS_FILTER    = -1
    MONITORING_TYPE1 = 0
    MONITORING_TYPE2 = 1
    DIAGNOSTIC_TYPE1 = 2
    DIAGNOSTIC_TYPE2 = 3
    DIAGNOSTIC_TYPE3 = 4

class ecgHPFTypeDef(common.CtypesEnum):
    ECG_HPF_TYPE_IIR 		= 0
    ECG_HPF_TYPE_FIR		= 1

class ecgNFTypeDef(common.CtypesEnum):
    ECG_NF_TYPE_DISABLE	 = 0
    ECG_NF_TYPE_FIR_50HZ = 1
    ECG_NF_TYPE_FIR_60HZ = 2
    ECG_NF_TYPE_IIR_50HZ = 3
    ECG_NF_TYPE_IIR_60HZ = 4

class ecgArtifactRemovalTypeDef(common.CtypesEnum):
    ARTIFACT_REMOVAL_TYPE_0 = 0
    ARTIFACT_REMOVAL_TYPE_1 = 1

class ecgfirlpfTypeDef(Structure):
    _fields_ = [
		("xt", c_int32 * ECG_FIRLPF_NTAP2),	# The array size should be the largest of ECG_FIRLPF_NTAP and ECG_FIRLPF_NTAP2
		("en", c_int8),
		("pktlossblankcnt", c_int8),
		("numTap", c_int32)
	       ]

class ecgiirhpfTypeDef(Structure):
    _fields_ = [
		("ynm1", c_float),
		("xnm1", c_float),
		("coeff", c_float),
		("en", c_int8)
	       ]

class ecgfirhpfTypeDef(Structure):
    _fields_ = [
		("L", c_uint8),
		("Nb", c_uint8),
		("Nf", c_uint8),
		("lpf_idx", c_uint16),
		("lpf_interpolate_idx", c_uint16),
		("hpf_idx", c_uint16),
		("lpf_interpolate_buf", c_int32 * ARRAY_SIZE1),
		("lpf_buf", c_int32 * ARRAY_SIZE2),
		("hpf_buf", c_int32 * ARRAY_SIZE3),
	       ]

class ecgfirnfTypeDef(Structure):
    _fields_ = [
		("xt", c_int32 * NF_Len2),  		# The array size should be the largest of NF_Len and NF_Len2
		("en", c_int8),
		("pktlossblankcnt", c_int16),
		("numTap", c_int32)
	       ]

class ecgiirnfTypeDef(Structure):
    _fields_ = [
		("ynm1", c_float),
		("xnm1", c_float),
		("ynm2", c_float),
		("xnm2", c_float),
		("a1", c_float),
		("a2", c_float),
		("b0", c_float)
	       ]

class filterTypeDef(Structure):
    _fields_ = [
		("out", c_int32 * MAX_BLOCK_SIZE),
		("buffer", c_int32 * MAX_FILT_DELAY),
		("xin_buffer", c_int32 * MAX_HPF_DELAY),
		("index_filt", c_uint16),
		("index_delay", c_uint16),
		("invalidsamp", c_int32)
	       ]

class filterstageTypeDef(Structure):
    _fields_ = [
		("lpf", filterTypeDef),
		("hpf", filterTypeDef)
	       ]

class swtTypeDef(Structure):
    _fields_ = [
		("level", c_uint8),
		("Ntap", c_uint8),
		("l1", c_int16 * MAX_SWT_NTAP),
		("h1", c_int16 * MAX_SWT_NTAP),
		("l2", c_int16 * MAX_SWT_NTAP),
		("h2", c_int16 * MAX_SWT_NTAP),
		("dfilt", filterstageTypeDef * MAX_LEVEL),
		("rfilt", filterstageTypeDef * MAX_LEVEL)
	       ]

class lpfthrTypeDef(Structure):
    _fields_ = [
		("thr", c_uint16),
		("cnt", c_uint16),
		("blank", c_uint8),
		("in_buf_index", c_uint16),
		("avg_buf_index", c_uint16),
		("avg_buf", c_int32 * N_AVG_LPF),
		("in_buf", c_int32 * DELAY)
	       ]

class hpfthrTypeDef(Structure):
    _fields_ = [
		("ds", c_uint8),
                ("delay", c_uint16),
		("n_avg", c_uint16),
		("thr", c_uint16),
		("init_wait_time", c_uint16),
		("pow_min_thr", c_uint16),
		("cnt", c_uint16),
		("learn_thr_en", c_uint8),
		("hpf_state", c_int), #stateTypeDef
		("in_buf_index", c_uint16),
		("avg_buf_index", c_uint16),
		("blank", c_uint8),
		("Nsamples", c_uint16),
		("index", c_uint16),
		("std_ref", c_uint64),
		("std_dev", c_uint64 * N1_HPF),
		("avg_buf", c_int32 * N_AVG_HPF),
		("in_buf", c_int32 * DELAY)
	       ]

class filterthrTypeDef(Structure):
    _fields_ = [
		("lpfthr", lpfthrTypeDef),
		("hpfthr", hpfthrTypeDef * ECG_SWT_LEVEL)
	       ]

class ArtifactRemovalTypeDef(Structure):
    _fields_ = [
		("swt", swtTypeDef),
		("filtthr", filterthrTypeDef)
	       ]

class structecgStateDef(Structure):
    _fields_ = [
		("ecgFSType", c_int), 			#ecgFSTypeDef
		("ecgHPFType", c_int),			#ecgHPFTypeDef
		("ecgNFType", c_int), 			#ecgNFTypeDef
		("ecgArtifactRemovalType", c_int), 	#ecgArtifactRemovalTypeDef
		("statefirlpf", ecgfirlpfTypeDef),
		("stateiirhpf", ecgiirhpfTypeDef),
		("statefirhpf", ecgfirhpfTypeDef),
		("statefirnf", ecgfirnfTypeDef),
		("stateiirnf", ecgiirnfTypeDef),
		("stateArtifactRemoval", ArtifactRemovalTypeDef)
	       ]

class FilterDef(Structure):
    _fields_ = [
		("ecgfilter", c_int), #ecgfilterTypeDef
		("ecgnf", c_int),     #ecgNFTypeDef
		("ecgart", c_int),    #ecgArtifactRemovalTypeDef 
		("ecgfs", c_int)      #ecgFSTypeDef
	       ]

def filtertype_parsing(config):
    filterType = FilterDef(0,0,0,0)
    if('FilterType' in list(config['ConfigurationParams'].keys())):
        if(config['ConfigurationParams']['FilterType'] == 'BYPASS_FILTER'):
            filterType.ecgfilter = ecgfilterTypeDef.BYPASS_FILTER
        elif(config['ConfigurationParams']['FilterType'] == 'MONITORING_TYPE1'):
            filterType.ecgfilter = ecgfilterTypeDef.MONITORING_TYPE1
        elif(config['ConfigurationParams']['FilterType'] == 'DIAGNOSTIC_TYPE1'):
            filterType.ecgfilter = ecgfilterTypeDef.DIAGNOSTIC_TYPE1
        elif(config['ConfigurationParams']['FilterType'] == 'MONITORING_TYPE2'):
            filterType.ecgfilter = ecgfilterTypeDef.MONITORING_TYPE2
        elif(config['ConfigurationParams']['FilterType'] == 'DIAGNOSTIC_TYPE2'):
            filterType.ecgfilter = ecgfilterTypeDef.DIAGNOSTIC_TYPE2
        elif(config['ConfigurationParams']['FilterType'] == 'DIAGNOSTIC_TYPE3'):
            filterType.ecgfilter = ecgfilterTypeDef.DIAGNOSTIC_TYPE3

    if('Notch' in list(config['ConfigurationParams'].keys())):
        if(config['ConfigurationParams']['Notch'].lower() == 'disable'):
            filterType.ecgnf  = ecgNFTypeDef.ECG_NF_TYPE_DISABLE
        elif(config['ConfigurationParams']['Notch'].lower() == 'type1'): #FIR 50Hz notch
            filterType.ecgnf  = ecgNFTypeDef.ECG_NF_TYPE_FIR_50HZ
        elif(config['ConfigurationParams']['Notch'].lower() == 'type2'): #FIR 60Hz notch
            filterType.ecgnf  = ecgNFTypeDef.ECG_NF_TYPE_FIR_60HZ
        elif(config['ConfigurationParams']['Notch'].lower() == 'type3'): #IIR 50Hz notch
            filterType.ecgnf  = ecgNFTypeDef.ECG_NF_TYPE_IIR_50HZ
        elif(config['ConfigurationParams']['Notch'].lower() == 'type4'): #IIR 60Hz notch
            filterType.ecgnf  = ecgNFTypeDef.ECG_NF_TYPE_IIR_60HZ


    if('MotionCompensation' in list(config['ConfigurationParams'].keys())):
        if(config['ConfigurationParams']['MotionCompensation'].lower() == 'disable'):
            filterType.ecgart = ecgArtifactRemovalTypeDef.ARTIFACT_REMOVAL_TYPE_0
        else:
            filterType.ecgart = ecgArtifactRemovalTypeDef.ARTIFACT_REMOVAL_TYPE_1

    if(config['ConfigurePatch']['ECGChSps'][0] == 32):		# Assumption : Only first channel's sampling rate is checked and used
        filterType.ecgfs = common.FSTypeDef.FS_TYPE_244SPS	# ECGChSps of 32 means sampling rate is 244 sps
    elif(config['ConfigurePatch']['ECGChSps'][0] == 8):		# ECGChSps of 8 means sampling rate is 976 sps
        filterType.ecgfs = common.FSTypeDef.FS_TYPE_976SPS
    else:
        print("Invalid Sampling rate")				# Only sampling rate of 244 sps and 976 sps are currently supported
    return filterType





