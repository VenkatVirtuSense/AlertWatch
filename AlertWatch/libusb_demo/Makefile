INCLUDES=-I/home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/include
LIBS=-L/home/ubuntu/VirtuSense/alert_dependencies/opencv_3.1.0_withOpenMP/lib -lusb-1.0 \
-lopencv_core -lopencv_highgui -lopencv_imgcodecs -lopencv_imgproc -lopencv_videoio

libusb_demo: libusb_demo.cpp
	g++ -g -o $@ $< --std=c++17 $(INCLUDES) $(LIBS)
