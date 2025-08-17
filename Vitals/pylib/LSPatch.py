import json #line:1
import threading #line:2
import socket #line:3
import time #line:4
DataPort =49195 #line:9
RequestPort =49191 #line:10
BcastPort =49190 #line:11
isSignatureEnabled =0 #line:12
class Listener (threading .Thread ):#line:16
    def __init__ (self ,port ,callback ):#line:17
        threading .Thread .__init__ (self )#line:18
        self .port =port #line:19
        self .callback =callback #line:20
    def run (self ):#line:22
        global tlvDefn #line:23
        udp_socket =socket .socket (socket .AF_INET ,socket .SOCK_DGRAM )#line:24
        udp_socket .setsockopt (socket .SOL_SOCKET ,socket .SO_REUSEADDR ,1 )#line:25
        udp_socket .bind (('',self .port ))#line:26
        while True :#line:29
            packet ,(host ,_port )=udp_socket .recvfrom (5000 )#line:30
            if self .port ==BcastPort :#line:31
                bytes =bytearray (packet [4 :])#line:32
                parsed_packet =parseTlv (bytes ,tlvDefn [1 ]['V'])#line:33
            elif self .port ==RequestPort :#line:35
                bytes =bytearray (packet [4 :])#line:36
                parsed_packet =parseTlv (bytes ,tlvDefn [1 ]['V'])#line:37
            else :#line:40
                bytes =bytearray (packet )#line:41
            parsed_packet =parseTlv (bytes ,tlvDefn [1 ]['V'])#line:42
            self .callback (parsed_packet ,host )#line:44
def charArray2Str (char_array ):#line:47
    result =''#line:48
    for c in char_array :#line:49
        result +=chr (c )#line:50
    return result #line:51
class LSPatch ():#line:55
    def __init__ (self ,on_discovery_cb ,on_data_cb ,onError ):#line:56
        self .bcastList ={}#line:57
        self .sockConnected =False #line:58
        self .sock =socket .socket ()#line:59
        self .onDiscovery =on_discovery_cb #line:60
        self .onData =on_data_cb #line:61
        self .onError =onError #line:62
        self .IP =''#line:63
        self .socketTimer =threading .Timer (3 ,self .closeSocket )#line:64
        self .dataListener =Listener (DataPort ,self .OnData )#line:67
        self .discoveryListener =Listener (BcastPort ,self .OnDiscovery )#line:68
        self .dataListener .start ()#line:69
        self .discoveryListener .start ()#line:70
    def OnDiscovery (self ,bcast_data ,ip_addr ):#line:72
        patch_id =charArray2Str (bcast_data ['PatchInfo']['PatchId'])#line:74
        bcast_data ['PatchInfo']['PatchId']=patch_id #line:75
        bcast_data ['PatchInfo']['PatchIP']=ip_addr #line:76
        part_number =charArray2Str (bcast_data ['PatchInfo']['PartNumber'])#line:77
        bcast_data ['PatchInfo']['PartNumber']=part_number #line:78
        self .bcastList [patch_id ]=bcast_data #line:80
        self .onDiscovery (bcast_data )#line:81
    def OnData (self ,OOO0OOO000O000O0O ,OO000OO0000OOO0OO ):#line:83
        if type (OOO0OOO000O000O0O ['SensorData'])is dict :#line:90
            self .onData (OOO0OOO000O000O0O )#line:95
        else :#line:97
            OO0OO00OOO0O00OO0 =OOO0OOO000O000O0O ['SensorData']#line:99
            for i in range (0 ,len (OO0OO00OOO0O00OO0 )):#line:100
                O000OOO000OOOO0OO ={}#line:101
                O000OOO000OOOO0OO ['SensorData']=OO0OO00OOO0O00OO0 [i ]#line:102
                self .onData (O000OOO000OOOO0OO )#line:105
    def select (self ,patch_id ):#line:109
        global isSignatureEnabled #line:110
        if patch_id not in self .bcastList :#line:114
            return False #line:115
        try :#line:116
            if self .IP !=self .bcastList [patch_id ]['PatchInfo']['PatchIP']:#line:117
                self .closeSocket ()#line:118
        except :#line:119
            pass #line:120
        self .IP =self .bcastList [patch_id ]['PatchInfo']['PatchIP']#line:121
        if 'FeatureConfig'in self .bcastList [patch_id ]['ConfigurePatch'].keys ():#line:122
            isSignatureEnabled =(self .bcastList [patch_id ]['ConfigurePatch']['FeatureConfig']>>2 )and 1 #line:123
        else :#line:124
            isSignatureEnabled =0 #line:125
        return True #line:126
    def closeSocket (self ):#line:128
        try :#line:129
            self .sock .close ()#line:130
            self .sockConnected =False #line:131
        except :#line:132
            pass #line:133
    def setSocketTimer (self ):#line:135
        try :#line:136
            self .socketTimer .cancel ()#line:137
            self .socketTimer =threading .Timer (3 ,self .closeSocket )#line:138
        except :#line:139
            pass #line:140
        self .socketTimer .start ()#line:141
    def addSignature (payload ):#line:143
        prefix =b'\250\62'#line:145
        pangrams ="Packmyboxwithfivedozenliquorjugs Heavyboxesperformquickwaltzes"#line:147
        result =payload +prefix +bytes (pangrams )#line:149
        result =result +bytes (len (result ))#line:151
        return result #line:152
    def __send_to_patch (self ,message ,retry =True ):#line:155
        global tlvDefn #line:156
        bytes =buildTlv (message ,tlvDefn [1 ]['V'])#line:157
        if bytes is None :#line:158
            return False #line:159
        if ('stopAcq'in message .keys ())or ('TurnOff'in message .keys ())or ('Redirect'in message .keys ()):#line:167
            if isSignatureEnabled ==1 :#line:168
                bytes =addSignature (bytes )#line:169
        self .setSocketTimer ()#line:171
        if not self .sockConnected :#line:173
            self .sock =socket .socket ()#line:174
            self .sock .settimeout (3 )#line:175
            try :#line:176
                self .sock .connect ((self .IP ,RequestPort ))#line:179
            except :#line:180
                return self .__send_to_patch (message ,False )if retry else False #line:182
        try :#line:183
            self .sock .send (bytes )#line:184
            return True #line:185
        except :#line:186
            return self .__send_to_patch (message ,False )if retry else False #line:188
    def configure (self ,OOO0O000OOOOOOOO0 ):#line:190
        return self .__send_to_patch ({"ConfigPatch":OOO0O000OOOOOOOO0 })#line:191
    def start (self ):#line:193
        epoch_time =int (time .time ())#line:194
        return self .__send_to_patch ({"Start":{"EpochTime":epoch_time }})#line:195
    def stopAcquisition (self ):#line:197
        return self .__send_to_patch ({"stopAcq":{}})#line:198
        pass #line:199
    def turnOff (self ,erase_flash ):#line:201
        return self .__send_to_patch ({"TurnOff":{"EraseFlash":erase_flash }})#line:202
    def requestData (self ,seqs ):#line:204
        return self .__send_to_patch ({"DataRequest":{"Seqs":seqs }})#line:205
        pass #line:206
    def commit (self ,LongSync =False ):#line:208
        return self .__send_to_patch ({"Commit":{"SyncMode":LongSync }})#line:209
        pass #line:210
    def redirect (self ,dest_ip ):#line:212
        return self .__send_to_patch ({"Redirect":{"DestIP":dest_ip }})#line:213
        pass #line:214
    def configureSSID (self ,ssid ,password ):#line:216
        return self .__send_to_patch ({"ConfigureSSID":{"SSID":ssid ,"Password":password }})#line:217
        pass #line:218
import json #line:221
import sys #line:222
import binascii #line:223
import numpy as np #line:225
__author__ =['']#line:229
__version__ ='0.1'#line:230
def intFromBytes (bytes ,length ,signed =False ):#line:244
    result =0 #line:245
    if length ==1 :#line:246
        result =bytes [0 ]#line:247
    elif length ==2 :#line:248
        result =(bytes [0 ])+((bytes [1 ])<<8 )#line:249
    elif length ==4 :#line:250
        result =intFromBytes (bytes ,2 )+(intFromBytes (bytes [2 :],2 )<<16 )#line:251
    elif length ==6 :#line:252
        result =intFromBytes (bytes ,4 )+(intFromBytes (bytes [4 :],2 )<<32 )#line:253
    else :#line:254
        result =intFromBytes (bytes ,4 )+(intFromBytes (bytes [4 :],4 )<<32 )#line:255
    if signed :#line:256
        sign_bit =0x1 <<((length *8 )-1 )#line:257
        twos_complement =(2 **(length *8 ))#line:258
        if (result &sign_bit !=0 ):#line:259
            result =0 -twos_complement +result #line:260
    return result #line:261
def bytesFromInt (i ,length ):#line:266
    bytes =bytearray ()#line:267
    for byte_i in range (0 ,length ):#line:268
        byte =i &0xFF #line:269
        bytes .append (byte )#line:270
        i =(i >>8 )#line:271
    return bytes #line:272
def readTLV (bytes ):#line:276
    type =bytes [0 ]#line:279
    length =bytes [1 ]#line:281
    index =2 #line:283
    if length ==0 :#line:284
        length =bytes [3 ]*0xFF +bytes [2 ]#line:285
        index +=2 #line:286
    value =bytes [index :index +length +1 ]#line:288
    index +=length #line:289
    if index %2 !=0 :#line:291
        index +=1 #line:292
    return type ,length ,value ,bytes [index :]#line:295
def parseTlv (bytes ,definition ):#line:301
    result ={}#line:303
    while len (bytes )>3 :#line:304
        encoded_type ,length ,value ,bytes =readTLV (bytes )#line:305
        if encoded_type in definition :#line:311
            definition_type =definition [encoded_type ]#line:312
            value_type =definition_type ['V']if 'V'in definition_type else 'U'#line:313
            key =definition_type ['N']#line:314
            if type (value_type )is dict :#line:317
                inner =parseTlv (value ,value_type )#line:318
                if key in result :#line:320
                    if type (result [key ])==dict :#line:321
                        OO0000OOOOOOOO000 =result [key ]#line:322
                        result [key ]=[OO0000OOOOOOOO000 ]#line:323
                    result [key ].append (inner )#line:324
                else :#line:326
                    result [key ]=inner #line:327
            elif value_type =='A':#line:329
                if 'S'in definition_type :#line:330
                    element_size =definition_type ['S']#line:332
                else :#line:333
                    element_size =2 #line:334
                array =[]#line:336
                for i in range (0 ,int (length /element_size )):#line:338
                    array .append (intFromBytes (value ,element_size ))#line:339
                    value =value [element_size :]#line:340
                result [key ]=array #line:341
            elif value_type =='L':#line:345
                if 'S'in definition_type :#line:346
                    element_size =definition_type ['S']#line:348
                else :#line:349
                    element_size =2 #line:350
                array =[]#line:352
                for i in range (0 ,int (length /element_size )):#line:354
                    array .append (intFromBytes (value ,element_size ,True ))#line:355
                    value =value [element_size :]#line:356
                result [key ]=array #line:357
            elif value_type =='U'or value_type =='I':#line:361
                result [key ]=intFromBytes (value ,length ,value_type =='I')#line:362
    return result #line:366
def buildTlv (message ,definition ):#line:370
    bytes =bytearray ()#line:371
    for decoded_key in message :#line:374
        encoded_key ,definition_type =getValue (definition ,decoded_key )#line:377
        decoded_value =message [decoded_key ]#line:379
        if definition_type is None :#line:381
            continue #line:383
        if 'V' not in definition_type or definition_type ['V']=='I':#line:386
            int_size =definition_type ['S']if 'S'in definition_type else 2 #line:388
            bytes +=encodeTL (encoded_key ,int_size )#line:389
            bytes +=bytesFromInt (decoded_value ,int_size )#line:391
        elif definition_type ['V']=='S':#line:395
            length =len (decoded_value )#line:396
            bytes +=encodeTL (encoded_key ,length )#line:397
            for i in range (0 ,length ):#line:398
                bytes .append (decoded_value [i ])#line:399
        elif definition_type ['V']=='A':#line:402
            if 'S'in definition_type :#line:403
                element_size =definition_type ['S']#line:404
            else :#line:405
                element_size =2 #line:406
            length2 =len (decoded_value )#line:407
            length =length2 *element_size #line:408
            bytes +=encodeTL (encoded_key ,length )#line:409
            for i in range (0 ,length2 ):#line:410
                bytes +=bytesFromInt (decoded_value [i ],element_size )#line:411
        elif definition_type ['V']=='L':#line:417
            if 'S'in definition_type :#line:418
                element_size =definition_type ['S']#line:420
            else :#line:421
                element_size =2 #line:422
            length2 =len (decoded_value )#line:424
            length =length2 *element_size #line:425
            bytes +=encodeTL (encoded_key ,length )#line:426
            for i in range (0 ,length2 ):#line:427
                bytes +=bytesFromInt (decoded_value [i ],element_size )#line:428
        elif type (definition_type ['V'])is dict :#line:437
            inner_bytes =buildTlv (decoded_value ,definition_type ['V'])#line:438
            bytes +=encodeTL (encoded_key ,len (inner_bytes ))#line:439
            bytes +=inner_bytes #line:441
        if len (bytes )%2 !=0 :#line:445
            bytes +=b'\x00'#line:446
    return bytes #line:449
def encodeTL (encoded_type ,length ):#line:453
    bytes =bytearray ()#line:454
    bytes .append (encoded_type )#line:455
    if (length >0xFF ):#line:456
        bytes .append (0 )#line:457
        bytes +=bytesFromInt (length ,2 )#line:458
    else :#line:459
        bytes .append (length )#line:460
    return bytes #line:462
def getValue (definition ,decoded_key ):#line:466
    for encoded_key in definition :#line:467
        if definition [encoded_key ]['N']==decoded_key :#line:468
            return encoded_key ,definition [encoded_key ]#line:469
    return 0 ,None #line:471
def ascii2hex (ascii ):#line:474
    val =ord (ascii )#line:475
    if val >=ord ('a')and val <=ord ('f'):#line:476
        return val -ord ('a')+0xa #line:477
    return val -ord ('0')#line:478
def validatechecksum (bytes ,OOOO00OO000000OO0 ):#line:481
    stride =intFromBytes (bytes [2 :4 ],2 )#line:483
    if stride ==0 :#line:484
        return False #line:485
    stride =np .uint32 (stride )+4 #line:487
    elements_left =(len (bytes )/stride )#line:488
    O000OO00OO0OOOO0O =0 #line:490
    O000000O0O0OO0OO0 =stride #line:491
    OOOOOO0OO0O00O0OO =0 #line:492
    while elements_left :#line:494
        OOOOOO0OO0O00O0OO =0 #line:496
        OOOOOO0OO0O00O0OO =bytes [O000OO00OO0OOOO0O :O000000O0O0OO0OO0 ]#line:497
        OO0000O0OO000O0O0 =OOOOOO0OO0O00O0OO [OOOO00OO000000OO0 :(OOOO00OO000000OO0 +4 )]#line:500
        OO0000O0OO000O0O0 =intFromBytes (OO0000O0OO000O0O0 ,4 )#line:501
        for OO0000O0O0OOOOOO0 in range (OOOO00OO000000OO0 ,OOOO00OO000000OO0 +4 ):#line:504
            OOOOOO0OO0O00O0OO [OO0000O0O0OOOOOO0 ]=0 #line:505
        O0O0OO00O0OOO0O00 =np .frombuffer (OOOOOO0OO0O00O0OO ,"uint32").sum ()#line:507
        O0O0OO00O0OOO0O00 =np .uint32 (O0O0OO00O0OOO0O00 )#line:508
        if O0O0OO00O0OOO0O00 !=OO0000O0OO000O0O0 :#line:509
            return False #line:510
        O000OO00OO0OOOO0O =stride #line:511
        O000000O0O0OO0OO0 +=stride #line:512
        elements_left -=1 #line:513
    return True #line:514
tlvDefn ={1 :{'V':{1 :{'V':{1 :{'S':4 ,'N':'Seq'},2 :{'V':'L','N':'ECG0'},3 :{'V':'L','N':'ECG1'},4 :{'V':'L','N':'ECG2'},5 :{'V':'L','N':'ECG3'},6 :{'V':'L','N':'ECG4'},7 :{'V':'L','N':'ECG5'},8 :{'V':'L','N':'ECG6'},9 :{'V':'L','N':'ECG7'},10 :{'S':4 ,'V':'L','N':'Respiration'},11 :{'N':'IAGain'},12 :{'N':'LeadStatus'},13 :{'V':'L','N':'Accel'},14 :{'N':'RLDInformation'},16 :{'V':'I','N':'Temperature'},17 :{'N':'vBat'},18 :{'S':1 ,'V':'A','N':'PatchId'},19 :{'V':'A','N':'SPO2'},20 :{'V':'A','N':'SPO2Info'},32 :{'S':6 ,'N':'TsECG'},33 :{'S':6 ,'N':'TsResp'},34 :{'S':6 ,'N':'TsTemp'},35 :{'S':6 ,'N':'TsAccel'},36 :{'S':6 ,'N':'TsSpO2'},37 :{'S':6 ,'N':'TsECG0'},38 :{'S':6 ,'N':'TsECG1'},39 :{'S':6 ,'N':'TsECG2'},40 :{'S':6 ,'N':'TsECG3'},41 :{'S':6 ,'N':'TsECG4'},42 :{'S':6 ,'N':'TsECG5'},43 :{'S':6 ,'N':'TsECG6'},44 :{'S':6 ,'N':'TsECG7'},48 :{'V':'A','N':'FuelGauge'},247 :{'S':4 ,'N':'Checksum'}},'N':'SensorData'},2 :{'V':{1 :{'S':1 ,'V':'A','N':'PatchId'},2 :{'S':1 ,'V':'A','N':'MacId'},3 :{'S':1 ,'V':'A','N':'SerialNum'},4 :{'S':1 ,'V':'A','N':'PartNumber'}},'N':'PatchInfo'},3 :{'V':{1 :{'V':'A','N':'IAConvLo1mv'},2 :{'V':'A','N':'IAConvHi1mv'},3 :{'V':'A','N':'Resp1Ohm'},4 :{'S':4 ,'V':'L','N':'TempCalib'},5 :{'V':'L','N':'AccelCalib'},6 :{'V':'A','N':'SpO2Calib'},7 :{'S':1 ,'V':'A','N':'IAGainLo'},8 :{'S':1 ,'V':'A','N':'IAGainHi'}},'N':'SensorCalibration'},4 :{'V':{1 :{'N':'ECGSupportedCh'},3 :{'S':1 ,'V':'A','N':'ECGChSps'},5 :{'N':'ClockDiv'},6 :{'V':'A','N':'ECGWiring'},7 :{'N':'RespirationConfig'},8 :{'N':'StorageSize'},9 :{'N':'MaxPatchLife'},10 :{'S':1 ,'V':'A','N':'AccelInfo'},11 :{'S':1 ,'V':'A','N':'TempSupported'},14 :{'N':'SyncMode'},15 :{'V':'A','N':'NetworkPorts'},16 :{'V':'A','N':'MaxLatency'},17 :{'N':'PatchStatus'},18 :{'S':4 ,'N':'TotalAvailSequence'},19 :{'S':4 ,'N':'StartTime'},21 :{'S':4 ,'N':'DestIP'},22 :{'V':'A','N':'MaxLatencySpO2'},23 :{'V':'A','N':'SpO2Config'},24 :{'N':'FeatureConfig'},32 :{'N':'PSConfig'},33 :{'N':'RequestBufferLen'},48 :{'N':'RangeEndSequenceNumber'}},'N':'Capability'},5 :{'V':{32 :{'N':'PSConfig'},1 :{'N':'ECGSupportedCh'},3 :{'S':1 ,'V':'A','N':'ECGChSps'},5 :{'N':'ClockDiv'},7 :{'N':'RespirationConfig'},9 :{'N':'PatchLife'},10 :{'S':1 ,'V':'A','N':'AccelInfo'},11 :{'S':1 ,'V':'A','N':'TempSupported'},14 :{'N':'SyncMode'},15 :{'V':'A','N':'NetworkPorts'},16 :{'V':'A','N':'MaxLatency'},22 :{'V':'A','N':'MaxLatencySpO2'},23 :{'V':'A','N':'SpO2Config'},24 :{'N':'FeatureConfig'}},'N':'ConfigurePatch'},7 :{'V':{1 :{'S':4 ,'N':'FWVersion'},2 :{'S':4 ,'N':'Hash'},3 :{'S':4 ,'N':'ProjVersion'}},'N':'VersionInfo'},8 :{'V':{19 :{'S':4 ,'N':'EpochTime'},21 :{'S':4 ,'N':'DestIP'}},'N':'Start'},9 :{'N':'StopAcq'},10 :{'V':{14 :{'N':'SyncMode'}},'N':'Commit'},11 :{'V':{20 :{'N':'EraseFlash'}},'N':'TurnOff'},12 :{'N':'Identify'},13 :{'V':{3 :{'S':1 ,'V':'A','N':'SSID'},4 :{'S':1 ,'V':'A','N':'Password'}},'N':'ConfigureSSID'},14 :{'V':{1 :{'S':4 ,'V':'A','N':'Seqs'},15 :{'S':4 ,'V':'A','N':'RangeReq'}},'N':'DataRequest'},15 :{'V':{21 :{'S':4 ,'N':'DestIP'}},'N':'Redirect'},16 :{'N':'Ok'},17 :{'N':'Fail'},18 :{'V':{23 :{'V':'A','N':'SpO2Config'}},'N':'ConfigSpO2'},19 :{'V':{1 :{'N':'Repeat'},2 :{'S':1 ,'V':'A','N':'RedGreenValue'},3 :{'S':1 ,'V':'A','N':'Duration'}},'N':'ProgramLED'}},'N':'TlvDefinition'}}#line:561
