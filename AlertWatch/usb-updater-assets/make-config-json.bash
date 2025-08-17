#!/usr/bin/env bash

if [ $# -ne 2 ]; then
	echo "Usage: $0 [pwd to the source file] $1 [pwd to the target output file]"
	exit 1
fi
SOURCE_PATH="$1"
TARGET_PATH="$2"

# The source JSON file should contains the settings of VA and AW and formatted like the following example.
# {
#   "configs": {
#     "alert_watch": {},
#     "virtu_alert": {}
#   },
#   "machine_id": "a23347d748b2c27eb519007e633c8f46",
#   "parent_sep_hash": "sha256:5ba75a084b8220fb8073fbd50449e039eb305ac18867add58ebc4019cae6aa54",
#   "restart_virtualert": true,
#   "version": "mef_HW7GRDHM_2020_12Dec_02"
# }
# This can be copied from the target NUC's config page "Last 5 edits" from ACS.
# IMPORTANT: make sure that the "machine_id" matches with the target NUC.

# Read the source file to get config_sep string
CONFIG_SEP_STR=$(jq -c . $SOURCE_PATH)
# echo $CONFIG_SEP_STR
# Encode the config_sep string to base64
CONFIG_SEP_STR_BASE64=$(echo -n "$CONFIG_SEP_STR" | base64 -w 0)
# echo $CONFIG_SEP_STR_BASE64

CLOUD_CONFIG_STR="{\"edit_proposal_b64\":\"$CONFIG_SEP_STR_BASE64\",\"signatures\":[],\"certificates\":[],\"version\":\"2020-11Nov-24\"}"
# echo $CLOUD_CONFIG_STR
CLOUD_CONFIG=$(echo $CLOUD_CONFIG_STR | sed 's/"/\\"/g') # have to convert each '"' to '\"'
# echo $CLOUD_CONFIG

# TODO: get the whole config json from ACS (e.g. config_curl.reply_buffer in Watchdog::got_config_reply)
config_json="{ \"acs_reply\": { \"config_sep\":\"$CLOUD_CONFIG\", \"sshd\": { \"enable_until\": null, \"authorized_keys\": \
[\"ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAABgQD33HzRitJzMdB2JDhlEM6O7LncnLcq+Bk65XcYAZes0SeD2wXw/GdL3L5VJoayCxLlRUWgSU34S9U4Rs8Z44hUKej2LXJnuhfBaNh \
KB7ZTRTsOJrbes3BK20MBkIy5HBVQEYjxWD9OUylDTFgX0zQdW55v4ptJOpIfYrXbXuepEh+gcvhpR/5zyhCmvWz76HFMm5C8BKnoLx321crvU2vlmruDveF33H3X+SY2TnYD0pFZd4uUl \
G8LaHRinnNgh3tvTcQ4ex/+T7yrIf5L9FTn4aHclMazov199ZtTo6TL+3pnOFFS4RXUZs6caccM7dffmSzyoUaq48bv9b7E2y1zlBFNxwu+2moeagWyuYspMJMdkUutydx1gqV2TkVwnZ+ \
y3+wNKsfViGkRfUDkTi9r1jtiwQ6bDhveU2q7sgy5uI6b/qkfCts300w3PMA/hPwRlOp0jHSom4AcarjvP41Oz0L2pqfcNX/huuIlyAlKAOfO1pHm97Y2ed1oRrCWz5M= vst@vstalert\", \
\"ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAACAQChbbl/QxeS617XNvoBZruDCgUX/qfSHAZGPjXvY5ZGs/aUDcY2oDiAmG+gRwE7ygPZOGaCG5QdCJSoc/oklyNFkTVhOvNBy4A6rG0U \
nVD75K8hVUzC3xBvRXgfUC9GbfaxvrNEN6G/mWAksHEgeCj/xOnWwWvOEBTENkxHW3Y4Q8wAc5dpovr9X4/K690A8W+6omLngYtc1rCtLaWTwXu8qKllFBTdwJsODhmZ3MSiNGM8NTNJPJ \
IYhMtNsEhcXlJ5pR/lG2zSEByLz7jNDkMofVr3zyilk+jk4+DWMP+s4eD8+mVekZiWcwNbwcS4e9sD4UY4v63w1utMxtb8uVJcTysa6ARvK74v0Aaua0YWSoyyqGSNBFphnAP4T4qzVRtb \
GY1LhwL5VHKiVs1kkfUhkuhDr1E1X1MrA6ASNYai1KPvG7WRtEDcwr2cFI5dBB/4yet9lqvhkiYsyrpeqp84yr57+MLr4WWZLRrkDlviZ201wnoh6njSQ0X3PMYxoPc3RGO46SIgu+/3qV \
MRkhl7aSOz58sXtdeKFjdGBC0HmTXQctjOnbrx/Ig5usIie8a3D2hTHOHp032bIyxGkzKxIAP8717CHiIixr/2Z4fGwaKd3QLS+Pd+agQeJlc7vZa/m17aX/qtiU4s56apn8fKc6soSSLE \
td9dqlVgaxLzsw== kasturij@virtusense.com\", \
\"ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAABgQCojf+FEU19mPBUbEwfYEBdmrKgLm5WAvQnliIOr6qI8FvLfirhsk1xYSgtC0f4rjPXJ90sO/tCfPKIP6OqQE7+Di6O386yZ5fHKUFo \
Tf5DGngRfARzQssQIGVY30n32fpwfpCEtSI81fFODIm5Yl9ZQJt4wLMMSkSVjSCO13rWG0Y8xGju5oIDL5qC1BAE9Py+ea18xXb5NRM24VDoFHD0XMKvhxnzcUQM9ohtNRn16DbQH8C3OL \
yAJPj7Mq11paarvUJ1n1fNvXMt+VlISq80xSoLD+o9AyEEP6nNlKFQ8NQzOL/xkkqaT342oPlTTN081GXQq5IsjWxDOXOrXfevqewm3q3jyuDssct03E8RaxceUC2zNRjnAWJt7xk2LhBP \
BVwpf5t3qoCWWrWcXOPlfLdQBsCr4pssHN0mVgzoSrzFQqvIqA6NwuOfDjQSd5EeplUfymLW40SeHxY7m5Hl5ygNSzlj9d7UM9zjuBEB6kLAomirFJZI6mDr72Dsy7M= ubuntu@ubuntu \
-X510UNR\" ] }, \"download_list\":null, \"update_command\":null } }"

# echo $config_json
echo "$config_json" > $TARGET_PATH