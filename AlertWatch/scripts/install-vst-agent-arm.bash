#!/usr/bin/env bash
# Usage: sudo bash install-vst-agent-arm.bash
# Attempts to install the system agent, if needed.

set -euo pipefail

# Exit if the agent appears to already be running
systemctl is-enabled vst_agent_blue > /dev/null && exit 1

mkdir -p /home/ubuntu/VirtuSense/Agent/persistent
mkdir -p /home/ubuntu/VirtuSense/Agent/versions

curl \
--cacert installed-version/Alert/cacert.pem \
--proto '=https' --tlsv1.2 --fail \
--user "user:ivy spill flask dent scoff dill dove panda taunt wilt" \
--output /etc/systemd/system/vst_agent_blue.service \
--limit-rate 100000 \
--max-time 3600 \
https://vstalert-update.com/alert-updates/agent/bootstrap/vst_agent_blue_arm.service

# Different from what Git has, because ACS trims the newline

(echo "34bed09c9860d5c06cc8c25c84557736e22f6ad75bc413ce0db2598a7ebb8142c93f8899770dd7e772c2cfcad14c2e4b  /etc/systemd/system/vst_agent_blue.service" | sha384sum --check) ||
(echo "a8466712f47c94dfcfe58a760cc7eb9125855f074b5f8dd55a6dffafa50a6b30adc33c1af9f85f560e4b8b3d9b7935b4  /etc/systemd/system/vst_agent_blue.service" | sha384sum --check)

curl \
--cacert installed-version/Alert/cacert.pem \
--proto '=https' --tlsv1.2 --fail \
--user "user:ivy spill flask dent scoff dill dove panda taunt wilt" \
--output /home/ubuntu/VirtuSense/Agent/versions/Agent_blue \
--limit-rate 100000 \
--max-time 3600 \
https://vstalert-update.com/alert-updates/agent/bootstrap/Agent-e29937d9-arm

echo "e29937d9f045b6276dd8d23953c4a9e1b919f8f5a9faabeb34c47ed689daaac9499cd60d13d6d7a03686576b22dad2b0  /home/ubuntu/VirtuSense/Agent/versions/Agent_blue" | sha384sum --check

chmod 700 /home/ubuntu/VirtuSense/Agent/versions/Agent_blue

sync --file-system /home/ubuntu/VirtuSense/Agent/versions/Agent_blue

systemctl daemon-reload
systemctl start vst_agent_blue
systemctl enable vst_agent_blue
