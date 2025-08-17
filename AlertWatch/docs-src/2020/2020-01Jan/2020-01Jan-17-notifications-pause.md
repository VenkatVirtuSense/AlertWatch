# Proposal to let the notifications server communicate things to VirtuAlert

We can tunnel it through an opaque object in the heartbeat reply that AlertWatch
gets. AlertWatch will have to parse the reply still, but I can have a section
that's reserved for "Stuff AlertWatch doesn't need to touch".

Currently the heartbeat reply is like this:

{
    "Command":"off",
    "Risk":"high",
    "Violent_Type":"non_violent",
    "Expected_Alert_Version":"",
    "Volume":"100",
    "Language":"en-US"
}

And that would create a dynamicSettings-notifications.xml like this:

<settings>
	<DynamicSettings>
		<riskLevel>high</riskLevel>
		<violentType>non_violent</violentType>
		<volume>100</volume>
		<language_code>en-US</language_code>
	</DynamicSettings>
</settings>

So we could change the heartbeat reply to this:

{
    "Command":"off",
    "Risk":"high",
    "Violent_Type":"non_violent",
    "Expected_Alert_Version":"",
    "Volume":"100",
    "Language":"en-US",
	"Opaque": {
		"whatever":"whatever"
	}
}

Resulting in this dynamicSettings-notifications.xml:

<settings>
	<DynamicSettings>
		<riskLevel>high</riskLevel>
		<violentType>non_violent</violentType>
		<volume>100</volume>
		<language_code>en-US</language_code>
		<opaque>
			<whatever>whatever</whatever>
		</opaque>
	</DynamicSettings>
</settings>

AlertWatch will parse the whole JSON and treat the 'opaque' object
as a map of strings, which get translated directly into similar tags
in the <opaque> tag in the XML. The translation will be automatic so
that in the future we can just add more fields there without changing 
AlertWatch. It would be nice to have the risk and violentType in there,
but it's not necessary yet.

# Proposal for pausing / resuming from the notifications server

Add a "Pause" key in the opaque object described above. If the value
is "pause", we should be paused. If it's missing, empty, or "resume",
we should not be paused.

Since the notifications server is sending us this value with every heartbeat,
and the heartbeats are all guaranteed to arrive at VirtuAlert perfectly,
we can't do a timeout on our side.

If the server receives "pause" and "resume" events from the badge system,
they have to do the timeout on their side, making a decision like "We didn't
get another pause or resume for 15 minutes, so we're resuming" and tell us.
We will just do whatever the server says.

This state is separate from the remote pause state. The alerting will
be paused if either a remote pause or a server pause is in effect.

For example:

- System is monitoring
- Remote pause
- Server pause
- Remote resume
- System is still paused because of the server pause
- Server resume
- System resumes
