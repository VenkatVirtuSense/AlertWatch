# Front page re-design

The colors aren't precisely the same meaning as the notifications endpoint, and I won't bother putting in the icons unless we really need them.

It will show one "error" and one "warning". If there's no error, it shows green. If there's no warning, the warning line should be collapsed.

Errors from top priority to lowest priority are:

1. "Heartbeat missing" if we don't see a config heartbeat for 60 seconds
2. "Lost notifications endpoint" is VirtuAlert and AlertWatch are not reporting CURL_OK and HTTP 200 from the notifications endpoint.
3. "No patient" if the notifications endpoint is sending the "off" command and Alert is stopped.
4. "Not monitoring" if the sensor is stuck in calibration.
5. "Paused" if the sensor is paused from the remote / numpad.

Warnings from top priority to lowest priority are:

1. "Alert serial number doesn't match AlertWatch serial number"
2. "Unpopular notifications endpoint" meaning it might be on the demo endpoint
3. "Unknown notifications endpoint" for older versions of AlertWatch that don't send us their config.
4. "Dynamic settings edited" if the dynamicSettings-editable.xml file exists. I don't know if this is implemented in AlertWatch yet.
5. "Low disk space" if the internal flash memory has under 512 MiB free.

Changing the priorities is easy if we want to re-order them.

# Database

I want the production config server to be able to dump a huge JSON of all the current
heartbeats, so that I can load that into the dev config server.

The dumping isn't too hard. It also has to be able to disable the loading feature in
production so that nobody accidentally hits it.

Maybe it should only load it from a file at startup?

But then it's basically using the JSON file as a bad database.

I don't think SQLite has a way to snapshot and clone live databases. You can do it manually
by opening a transaction and copying everything out, but it's a pain. At that point we can
just dump the JSON out from the DB.

So the next priority is still adding the DB in the first place.


