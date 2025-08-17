# Audit logging

The thought keeps coming up that most of our systems should have
some kind of audit logs.

The trouble is not regressing. If the audit log is meant to detect
access, who accesses the audit log? Who audits the auditor?

So the big feature of an audit log is to resist tampering.

That must mean, no single person can edit it. Ideally, it would
not permit any editing except autonomous deletion of old records.

Who can view it? If there's no PHI / PII, then probably anyone in
VirtuSense can view it.

AWS already has a product called CloudTrail that's supposed to provide
auditing for AWS assets. That's probably enough for that.

On DigitalOcean, I have root access to the VPS that runs both the 
config and update server. I have tried to put as little trust in
those programs as possible, but right now there is no auditing on
them at all. 

The point of an auditing system would be to detect attacks that are not
obvious from any other source. Especially if the attacker makes an 
effort to hide their trail.

Within the sensors, we might be able to use systemd's logging service(s).
But it will be vulnerable to anyone who can either get the root password
or pull the SD card from a Raspberry Pi.
