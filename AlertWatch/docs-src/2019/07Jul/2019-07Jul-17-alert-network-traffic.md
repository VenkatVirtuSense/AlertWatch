# Network traffic that VirtuAlert sends and receives

## Summary

VSTAlert sensors do not accept any incoming connections, and they primarily
connect out over TCP port 443, usually to an HTTPS server.

The IP addresses they connect to are not fixed, but we have a whitelist of domains.

## Domain names

VirtuAlert (and AlertWatch) makes outgoing HTTPS connections to these domains:

1. notifications.vstalert.com (Required for basic functions like alerting and console)
2. vstalert-update.com (Required for automatic updates and cloud-based configuration)
3. dev.vstalert.com (If testing on the dev endpoint)

## IP addresses

These domains do not have fixed IP addresses, but right now the IPs should be:

1. notifications.vstalert.com is 52.35.154.162
2. vstalert-update.com is 165.22.184.120
3. dev.vstalert.com is also 52.35.154.162

The IP addresses may change in the future without warning.

The Alert sensors use whatever DHCP and DNS are provided by the site's WiFi connection.
They do not need a fixed IP address. The site's DNS should resolve the 3 domains above.

## TLS

Alert uses HTTPS for all connections to those domains, so it will be outgoing TCP on port 443.
Plaintext HTTP is not used, so port 80 is not needed.

The following TLS versions were found by using the "curl" client to connect to each server:

1. notifications.vstalert.com uses "TLSv1.2 / ECDHE-RSA-AES256-GCM-SHA384"
2. vstalert-update.com uses "TLSv1.2 / ECDHE-RSA-AES256-GCM-SHA384"
2. dev.vstalert.com uses "TLSv1.2 / ECDHE-RSA-AES256-GCM-SHA384"

## TeamViewer

Currently the only 'incoming' connection we expect is through TeamViewer, which we use
for remote administration and maintenance. We are moving away from TeamViewer long-term
but right now all deployed VSTAlert sensors have it running.

Here is what TeamViewer says about their networking, from https://www.teamviewer.com/en-us/trust-center/faq/

> Can you provide a list of IP addresses that TeamViewer uses?

> TeamViewer IPs are not on the same subnet, and they can change at any time so there is no set list
> All that’s needed is to whitelist *.teamviewer.com or open port 5938 on the firewall.

From https://community.teamviewer.com/t5/Knowledge-Base/Which-ports-are-used-by-TeamViewer/ta-p/4139

> TeamViewer makes outbound connections to the internet, which are usually not blocked by firewalls.

> TeamViewer prefers to make outbound TCP and UDP connections over port 5938 – 
> this is the primary port it uses, and TeamViewer performs best using this port. 
> Your firewall should allow this at a minimum.

> If TeamViewer can’t connect over port 5938, it will next try to connect over TCP port 443.

> If TeamViewer can’t connect over port 5938 or 443, then it will try on TCP port 80. 
> The connection speed over this port is slower and less reliable than ports 5938 or 443, 
> due to the additional overhead it uses, and there is no automatic reconnection if the 
> connection is temporarily lost. For this reason port 80 is only used as a last resort.

I don't know what they mean by overhead.

I'm guessing since it only makes outgoing connections, they have both TeamViewer clients
connect out to a server TeamViewer runs, and then the server acts as a relay.
I'm not sure if TeamViewer uses end-to-end encryption or not.

> The TeamViewer software makes connections to our master servers located around the world. 
> These servers use a number of different IP address ranges, which are also frequently changing. 
> As such, we are unable to provide a list of our server IPs. 
> However, all of our IP addresses have PTR records that resolve to *.teamviewer.com. 
> You can use this to restrict the destination IP addresses that you allow through your firewall or proxy server.

> TeamViewer only ever initiates outgoing data connections through a firewall, 
> so it is sufficient to simply block all incoming connections on your firewall 
> and only allow outgoing connections over port 5938, regardless of the destination IP address.

## PageKite

We are considering PageKite as a supplement or replacement for remote admin.

PageKite explains their networking here:

https://pagekite.net/wiki/Floss/PageKiteProtocol/#handshake

PageKite, like TeamViewer, connects out on TCP port 443 to a cloud server.
However, since PageKite is open-source, we would run our own servers instead of using
PageKite's. 

This would allow us to privately tunnel SSH or a web server for reading log files or
images. The firewall doesn't see any incoming connection, PageKite would connect out
to our server and then open a reverse tunnel into the sensor.

The advantages are that it would be faster than remote desktop, use much less CPU,
and we could restrict access to it more easily than with TeamViewer. Remote desktop
is overkill for something like reading logs or changing config files.
