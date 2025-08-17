if __name__== "__main__":
  import json
  import sensor_proc
  f = open('/home/pi/Downloads/RPv2.4.3/ref_input_output/1A_case1/ip/Broadcast.json')
  broadcast_pkt = json.load(f)
  f.close()
  f = open('Config.json')
  config = json.load(f)
  f.close()


  broadcast_pkt.update(config)
  p = sensor_proc.SensorProc(broadcast_pkt)
  waveparams = p.sensor_proc_get_waveformparams(broadcast_pkt)
  print(waveparams)
  f = open('/home/pi/Downloads/RPv2.4.3/ref_input_output/1A_case1/ip/RecData_1.json')
  while True:
    line = f.readline()
    if line == "":
      break
    data_pkt = json.loads(line)
    y = p.sensor_proc(data_pkt)
    print("out-->", y)
  f.close()
