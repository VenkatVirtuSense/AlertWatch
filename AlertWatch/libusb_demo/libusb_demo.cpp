#include <chrono>
#include <fstream>
#include <iostream>
#include <optional>
#include <thread>
#include <vector>

#include "libusb-1.0/libusb.h"

#include <opencv2/highgui.hpp>
#include <opencv2/videoio.hpp>

using namespace std;
using namespace chrono;

// RAII wrappers

struct UsbContext {
	libusb_context * ctx = nullptr;
	
	static optional <UsbContext> create () {
		UsbContext x;
		if (libusb_init (&x.ctx) != 0) {
			return nullopt;
		}
		return std::move (x);
	}
	
	UsbContext & operator = (UsbContext && o) {
		ctx = o.ctx;
		o.ctx = nullptr;
		return *this;
	}
	
	UsbContext (UsbContext && o) {
		*this = std::move (o);
	}
	
	~UsbContext () {
		// I have the weirdest feeling that I'm not using std::move properly
		if (ctx != nullptr) {
			libusb_exit (ctx);
			ctx = nullptr;
		}
	}
	
	libusb_context * operator * () const {
		return ctx;
	}
	
private:
	UsbContext () = default;
	UsbContext (const UsbContext &) = delete;
	UsbContext & operator = (const UsbContext &) = delete;
};

struct UsbDeviceHandle {
	libusb_device_handle * handle = nullptr;
	
	static optional <UsbDeviceHandle> create (libusb_device * device) {
		UsbDeviceHandle x;
		if (libusb_open (device, &x.handle) != 0) {
			return nullopt;
		}
		return std::move (x);
	}
	
	UsbDeviceHandle & operator = (UsbDeviceHandle && o) {
		handle = o.handle;
		o.handle = nullptr;
		return *this;
	}
	
	UsbDeviceHandle (UsbDeviceHandle && o) {
		*this = std::move (o);
	}
	
	~UsbDeviceHandle () {
		if (handle != nullptr) {
			libusb_close (handle);
			handle = nullptr;
		}
	}
	
	libusb_device_handle * operator * () const {
		return handle;
	}
	
private:
	UsbDeviceHandle () = default;
	UsbDeviceHandle (const UsbDeviceHandle &) = delete;
	UsbDeviceHandle & operator = (const UsbDeviceHandle &) = delete;
};

const uint8_t CONTROL_READ = 0xc0;
const uint8_t CONTROL_WRITE = 0x40;

const uint8_t REQUEST_GET_PARAMETER = 0x81;
const uint8_t REQUEST_SET_PARAMETER = 0x82;
const uint8_t REQUEST_GET_VARIABLES = 0x83;
const uint8_t REQUEST_SET_SERVO_VARIABLE = 0x84;
const uint8_t REQUEST_SET_TARGET = 0x85;

const unsigned int timeout = 5000;

const uint16_t servo_count = 6;
const uint16_t sizeof_servo_data = 2 + 2 + 2 + 1;
const uint16_t sizeof_micro_maestro_vars = 1 + 1 + 2 + 2 + 2 * 3 + 2 * 32 + 2 * 10 + 1 + 1;

int get_variables (libusb_device_handle * handle, vector <uint8_t> & buffer) {
	const uint16_t variables_size = sizeof_micro_maestro_vars + servo_count * sizeof_servo_data;
	
	buffer.resize (variables_size);
	auto rc = libusb_control_transfer (handle, CONTROL_READ, REQUEST_GET_VARIABLES, 0, 0, buffer.data (), buffer.size (), timeout);
	if (rc < LIBUSB_SUCCESS) {
		return rc;
	}
	//cout << "Read " << rc << " bytes" << endl;
	if (rc != variables_size) {
		return LIBUSB_ERROR_OTHER;
	}
	buffer.resize (rc);
	
	return LIBUSB_SUCCESS;
}

int get_position (libusb_device_handle * handle, uint16_t & pos, uint16_t & target)
{
	vector <uint8_t> buffer;
	int rc = 0;
	rc = get_variables (handle, buffer);
	if (rc != LIBUSB_SUCCESS) {
		return rc;
	}
	
	const auto servo_idx = 0;
	const auto cursor = sizeof_micro_maestro_vars + servo_idx * sizeof_servo_data;
	
	pos = buffer [cursor + 0] | ((uint16_t)buffer [cursor + 1] << 8);
	target = buffer [cursor + 2] | ((uint16_t)buffer [cursor + 3] << 8);
	
	return LIBUSB_SUCCESS;
}

int set_target (libusb_device_handle * handle, uint16_t target)
{
	auto rc = libusb_control_transfer (handle, CONTROL_WRITE, REQUEST_SET_TARGET, target, 0, nullptr, 0, timeout);
	return rc;
}

int save_jpeg (cv::VideoCapture & camera, const string & file_name) {
	const auto start_time = steady_clock::now ();
	
	if (! camera.grab ()) {
		cout << "Could not grab from RGB camera" << endl;
		return 1;
	}
	
	const auto grabbed_time = steady_clock::now ();
	//cout << "Grabbed RGB frame in " << duration_cast <microseconds> (grabbed_time - start_time).count () << " us." << endl;
	
	cv::Mat rgb_frame;
	if (! camera.retrieve (rgb_frame)) {
		cout << "Could not retrieve from RGB camera" << endl;
		return 1;
	}
	
	const auto retrieved_time = steady_clock::now ();
	//cout << "Retrieved RGB frame in " << duration_cast <microseconds> (retrieved_time - grabbed_time).count () << " us." << endl;
	
	if (false) {
		ofstream f;
		f.open (file_name, ofstream::binary);
		if (! f.is_open ()) {
			return 1;
		}
		
		f.write ((const char *)rgb_frame.datastart, rgb_frame.dataend - rgb_frame.datastart);
	}
	
	cv::imwrite (file_name, rgb_frame);
	cv::imshow ("rgb", rgb_frame);
	cv::waitKey (1);
	
	const auto end_time = steady_clock::now ();
	cout << "Wrote RGB frame in " << duration_cast <microseconds> (end_time - retrieved_time).count () << " us." << endl;
	
	return 0;
}

int sleep_till_target (libusb_device_handle * handle, cv::VideoCapture & camera, const string & prefix)
{
	const milliseconds tick (200);
	auto next_tick = steady_clock::now () + tick;
	
	steady_clock::duration usb_duration (0);
	int32_t usb_command_count = 0;
	
	while (true) {
		uint16_t pos = 0;
		uint16_t target = 0;
		
		int rc = LIBUSB_SUCCESS;
		const auto start_time = steady_clock::now ();
		rc = get_position (handle, pos, target);
		const auto end_time = steady_clock::now ();
		usb_command_count += 1;
		usb_duration += (end_time - start_time);
		
		if (rc < LIBUSB_SUCCESS) {
			return rc;
		}
		
		// cout << "Target = " << target << ", Pos = " << pos << endl;
		
		if (target == pos) {
			break;
		}
		
		camera.grab ();
		cv::waitKey (1);
	}
	
	save_jpeg (camera, prefix + "_on_target.jpeg");
	
	// cout << "Average USB command time: " << (duration_cast <microseconds> (usb_duration).count () / usb_command_count) << " us" << endl;
	
	const auto settle_time = steady_clock::now () + milliseconds (10000);
	while (steady_clock::now () < settle_time) {
		camera.grab ();
		cv::waitKey (1);
	}
	
	save_jpeg (camera, prefix + "_settled.jpeg");
	
	return LIBUSB_SUCCESS;
}

int main () {
	cv::VideoCapture camera (0);
	
	save_jpeg (camera, "rgb_start_1.jpeg");
	save_jpeg (camera, "rgb_start_2.jpeg");
	
	const auto ctx = std::move (*UsbContext::create ());
	
	libusb_device ** list = nullptr;
	const auto num_devices = libusb_get_device_list (*ctx, &list);
	
	cout << "Found " << num_devices << " devices" << endl;
	
	const uint16_t VENDOR_POLOLU = 0x1ffb;
	const uint16_t PRODUCT_MICRO_MAESTRO = 0x0089;
	
	optional <UsbDeviceHandle> handle_opt;
	
	for (ssize_t i = 0; i < num_devices; i++) {
		const auto device = list [i];
		
		// I hope it's safe to allocate this on the stack. I know ffmpeg
		// had some warning about relying on struct size for ABIs.
		
		libusb_device_descriptor desc;
		if (libusb_get_device_descriptor (device, &desc) != 0) {
			break;
		}
		
		if (desc.idVendor == VENDOR_POLOLU && desc.idProduct == PRODUCT_MICRO_MAESTRO) {
			cout << "Found Micro Maestro" << endl;
			
			handle_opt = UsbDeviceHandle::create (device);
			
			cout << "Opened Micro Maestro" << endl;
		}
	}
	
	libusb_free_device_list (list, 1);
	list = nullptr;
	
	if (handle_opt == nullopt) {
		cout << "Could not find or open Micro Maestro" << endl;
		return 1;
	}
	const auto handle = std::move (*handle_opt);
	
	int rc = 0;
	
	const uint8_t PARAMETER_SERVO0_SPEED = 37;
	
	uint8_t servos_available = 0;
	rc = libusb_control_transfer (*handle, CONTROL_READ, REQUEST_GET_PARAMETER, 0, 1, &servos_available, 1, timeout);
	if (rc < 0) {
		cout << "Control transfer error = " << rc << endl;
		return 1;
	}
	
	cout << "Servos available = " << (int)servos_available << endl;
	
	cout << "Setting speed and accel limits" << endl;
	
	rc = libusb_control_transfer (*handle, CONTROL_WRITE, REQUEST_SET_SERVO_VARIABLE, 8, 0, nullptr, 0, timeout);
	if (rc < LIBUSB_SUCCESS) {
		cout << "Error while setting speed limit" << endl;
		return 1;
	}
	
	rc = libusb_control_transfer (*handle, CONTROL_WRITE, REQUEST_SET_SERVO_VARIABLE, 1, 0 | 0x80, nullptr, 0, timeout);
	if (rc < LIBUSB_SUCCESS) {
		cout << "Error while setting accel limit" << endl;
		return 1;
	}
	
	rc = libusb_control_transfer (*handle, CONTROL_WRITE, REQUEST_SET_PARAMETER, 0b00001000, PARAMETER_SERVO0_SPEED + (1 << 8), nullptr, 0, timeout);
	if (rc < LIBUSB_SUCCESS) {
		cout << "Error while setting speed in other place" << endl;
		return 1;
	}
	
	uint16_t pos = 0;
	uint16_t target = 0;
	rc = get_position (*handle, pos, target);
	if (rc != LIBUSB_SUCCESS) {
		cout << "Error while reading servo position and target" << endl;
		return 1;
	}
	
	const uint16_t neutral = 1465 * 4;
	const uint16_t radius = 663 * 4 / 2;
	const uint16_t min = neutral - radius;
	const uint16_t max = neutral + radius;
	
	cout << "Moving to neutral" << endl;
	rc = set_target (*handle, neutral);
	if (rc < LIBUSB_SUCCESS) {
		return 1;
	}
	rc = sleep_till_target (*handle, camera, "rgb_neutral");
	if (rc < LIBUSB_SUCCESS) {
		return 1;
	}
	
	for (uint32_t i = 0; i < 50; i++) {
		cout << "Moving to min" << endl;
		rc = set_target (*handle, min);
		if (rc < LIBUSB_SUCCESS) {
			return 1;
		}
		rc = sleep_till_target (*handle, camera, "rgb_min_" + std::to_string (i));
		if (rc < LIBUSB_SUCCESS) {
			return 1;
		}
		
		cout << "Moving to max" << endl;
		rc = set_target (*handle, max);
		if (rc < LIBUSB_SUCCESS) {
			return 1;
		}
		rc = sleep_till_target (*handle, camera, "rgb_max_" + std::to_string (i));
		if (rc < LIBUSB_SUCCESS) {
			return 1;
		}
	}
	
	return 0;
}
