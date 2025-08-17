# Normal HTTP proxying to python SimpleHTTPServer:

Server:

	python2.7 pagekite.py --clean \
	--isfrontend --ports=8080 \
	--domain=http:foo.vstalert-update.com:secret

Client:

	python2.7 pagekite.py --clean \
	--frontend=vstalert-update.com:8080 \
	--service_on=http:foo.vstalert-update.com:localhost:8000:secret

URL is constructed wrong:

	curl -H "Host: foo" vstalert-update.com:8080

Fixed: 

	http://foo.vstalert-update.com:8080/

# Proxying raw TCP to SSH server:

Server:

	python2.7 pagekite.py --clean \
	--isfrontend --ports=8080 --rawports=8081 --protos=http,raw \
	--domain=raw:foo.vstalert-update.com:secret

Client:

	python2.7 pagekite.py --clean \
	--frontend=vstalert-update.com:8080 \
	--service_on=raw:foo.vstalert-update.com:localhost:22:secret
	
~/.ssh/config:

	Host foo.vstalert-update.com
        CheckHostIP no
        ProxyCommand /usr/bin/nc -X connect -x %h:8080 %h %p


SSH:

	ssh -p 8081 ubuntu@foo.vstalert-update.com

Where did the 8080 come from? Where did 8081 go??
