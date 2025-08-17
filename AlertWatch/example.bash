#!/usr/bin/env bash

curl \
-H "Content-Type: application/json" \
-H "X-ApiKey: $API_KEY" \
-X POST \
-d "{ \"Action\": \"heartbeat\", \"Params\": {\"xmlstring\": \"$XML_B64\" } }" \
https://notifications.vstalert.com/actions/action
