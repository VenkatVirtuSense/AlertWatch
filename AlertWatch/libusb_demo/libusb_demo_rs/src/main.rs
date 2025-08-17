use std::{
	thread::sleep,
	time::{Duration, Instant},
};

use anyhow::anyhow;
use byteorder::{ByteOrder, NativeEndian};

const CONTROL: u8 = 0xc0;

const REQUEST_GET_PARAMETER: u8 = 0x81;
const REQUEST_SET_PARAMETER: u8 = 0x82;
const REQUEST_SET_SERVO_VARIABLE: u8 = 0x84;
const REQUEST_SET_TARGET: u8 = 0x85;

fn get_parameter <T: rusb::UsbContext> (open_device: &rusb::DeviceHandle <T>, parameter: u8, buf: &mut [u8]) 
-> anyhow::Result <()>
{
	let timeout = Duration::from_secs (5);
	
	let bytes_read = open_device.read_control (CONTROL, REQUEST_GET_PARAMETER, 0, parameter.into (), buf, timeout)?;
	if bytes_read != buf.len () {
		return Err (anyhow! ("Expected {}-byte parameter", buf.len ()));
	}
	
	Ok (())
}

fn get_parameter_u8 <T: rusb::UsbContext> (open_device: &rusb::DeviceHandle <T>, parameter: u8) 
-> anyhow::Result <u8>
{
	let mut buf = [0u8];
	get_parameter (open_device, parameter, &mut buf)?;
	
	Ok (buf [0])
}

fn get_parameter_u16 <T: rusb::UsbContext> (open_device: &rusb::DeviceHandle <T>, parameter: u8) 
-> anyhow::Result <u16>
{
	let mut buf = [0u8, 0];
	get_parameter (open_device, parameter, &mut buf)?;
	
	Ok (NativeEndian::read_u16 (&buf))
}

fn get_variables <T: rusb::UsbContext> (open_device: &rusb::DeviceHandle <T>) 
-> anyhow::Result <Vec <u8>> 
{
	let servo_count = 6;
	let sizeof_servo_data = 2 + 2 + 2 + 1;
	let sizeof_micro_maestro_vars = 1 + 1 + 2 + 2 + 2 * 3 + 2 * 32 + 2 * 10 + 1 + 1;
	let variables_size = sizeof_micro_maestro_vars + servo_count * sizeof_servo_data;
	assert_eq! (variables_size, 140);
	
	let timeout = Duration::from_secs (5);
	
	const REQUEST_GET_VARIABLES: u8 = 0x83;
	
	let mut buf = vec! [0u8; variables_size];
	let bytes_read = open_device.read_control (CONTROL, REQUEST_GET_VARIABLES, 0, 0, &mut buf, timeout)?;
	buf.truncate (bytes_read);
	Ok (buf)
}

fn monitor_position <T: rusb::UsbContext> (open_device: &rusb::DeviceHandle <T>) 
-> anyhow::Result <()> 
{
	let tick = Duration::from_millis (200);
	let mut next_tick = Instant::now () + tick;
	loop {
		let buf = get_variables (open_device)?;
		
		let sizeof_micro_maestro_vars = 1 + 1 + 2 + 2 + 2 * 3 + 2 * 32 + 2 * 10 + 1 + 1;
		let sizeof_servo_data = 2 + 2 + 2 + 1;
		
		let servo_0 = &buf [sizeof_micro_maestro_vars..sizeof_micro_maestro_vars + sizeof_servo_data];
		//println! ("{:?}", servo_0);
		
		let pos = NativeEndian::read_u16 (&servo_0 [0..2]);
		let target = NativeEndian::read_u16 (&servo_0 [2..4]);
		
		println! ("Target = {}, pos = {}", target, pos);
		
		if target == pos {
			break;
		}
		
		next_tick.checked_duration_since (Instant::now ()).map (sleep);
		next_tick += tick;
	}
	
	Ok (())
}

fn main () -> anyhow::Result <()> {
	const VENDOR_POLOLU: u16 = 0x1ffb;
	const PRODUCT_MICRO_MAESTRO: u16 = 0x0089;
	
	let mut open_device = None;
	
	for device in rusb::devices ()?.iter () {
		let device_desc = device.device_descriptor ()?;
		
		if device_desc.vendor_id () == VENDOR_POLOLU && device_desc.product_id () == PRODUCT_MICRO_MAESTRO { 
			println!("Bus {:03} Device {:03} ID {:04x}:{:04x}",
				device.bus_number (),
				device.address  (),
				device_desc.vendor_id (),
				device_desc.product_id ()
			);
			
			open_device = Some (device.open ()?);
		}
	}
	
	let open_device = open_device.expect ("Couldn't find Micro Maestro");
	
	const PARAMETER_SERVOS_AVAILABLE: u8 = 1;
	const PARAMETER_SERVO0_HOME: u8 = 30;
	const PARAMETER_SERVO0_MIN: u8 = 32;
	const PARAMETER_SERVO0_MAX: u8 = 33;
	const PARAMETER_SERVO0_NEUTRAL: u8 = 34;
	const PARAMETER_SERVO0_SPEED: u8 = 37;
	const PARAMETER_SERVO0_ACCELERATION: u8 = 38;
	
	let timeout = Duration::from_secs (5);
	
	println! ("Setting speed and accel limits");
	
	open_device.write_control (0x40, REQUEST_SET_SERVO_VARIABLE, 2, 0, &[], timeout)?;
	open_device.write_control (0x40, REQUEST_SET_SERVO_VARIABLE, 2, 0 | 0x80, &[], timeout)?;
	
	//let mut buf = [0u8, 0];
	//NativeEndian::write_u16 (&mut buf, 0b00001000);
	open_device.write_control (0x40, REQUEST_SET_PARAMETER, 0b00001000, u16::from (PARAMETER_SERVO0_SPEED) + (1 << 8), &[], timeout)?;
	
	println! ("Reading parameters");
	
	for (name, number) in &[
		("Servos available", PARAMETER_SERVOS_AVAILABLE),
		("Servo 0 min", PARAMETER_SERVO0_MIN),
		("Servo 0 max", PARAMETER_SERVO0_MAX),
		("Servo 0 speed", PARAMETER_SERVO0_SPEED),
		("Servo 0 accel", PARAMETER_SERVO0_ACCELERATION),
	] {
		let val = get_parameter_u8 (&open_device, *number)?;
		println! ("{} = {}", name, val);
	}
	
	for (name, number) in &[
		("Servo 0 home", PARAMETER_SERVO0_HOME),
		("Servo 0 neutral", PARAMETER_SERVO0_NEUTRAL),
	] {
		let val = get_parameter_u16 (&open_device, *number)?;
		println! ("{} = {}", name, val);
	}
	
	println! ("Reading variables");
	
	let buf = get_variables (&open_device)?;
	println! ("{:?}", buf);
	
	if true {
		let neutral = 1465 * 4;
		let radius = 663 * 4 / 2;
		let min = neutral - radius;
		let max = neutral + radius;
		
		let step_dur = Duration::from_secs (10);
		
		println! ("Moving to neutral");
		open_device.write_control (0x40, REQUEST_SET_TARGET, neutral, 0, &[], timeout)?;
		monitor_position (&open_device)?;
		sleep (step_dur);
		
		for _ in 0..50 {
			println! ("Moving to min");
			open_device.write_control (0x40, REQUEST_SET_TARGET, min, 0, &[], timeout)?;
			
			monitor_position (&open_device)?;
			sleep (step_dur);
			
			println! ("Moving to max");
			open_device.write_control (0x40, REQUEST_SET_TARGET, max, 0, &[], timeout)?;
			
			monitor_position (&open_device)?;
			sleep (step_dur);
		}
	}
	
	Ok (())
}
