# Transcribed from IntervalTimer.java in VitalWatch for Android

class IntervalTimer:
	def __init__ (self, interval, now):
		self.interval = interval
		self.next_timeout = now
	
	def get_next_timeout (self):
		return self.next_timeout
	
	def min_time (self, next_tick):
		return min (next_tick, self.get_next_timeout ())
	
	def tick (self, now):
		remaining = self.get_next_timeout () - now
		if remaining <= -self.interval:
			# Timer fell behind - Catch up all at once
			self.next_timeout = now + self.interval
			return True
		elif remaining <= 0:
			# Normal tick
			self.next_timeout += self.interval
			return True
		else:
			# Interval didn't elapse yet
			return False
	
	def reset (self, now):
		self.next_timeout = now + self.interval
	
	def reset_to_now (self, now):
		self.next_timeout = now
