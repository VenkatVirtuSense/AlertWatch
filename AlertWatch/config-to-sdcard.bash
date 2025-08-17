#!/usr/bin/env bash

SRC=~/VirtuSense/VirtuAlert
DEST=/media/ubuntu/VST_SD_config

pushd $DEST > /dev/null

cp $SRC/api-key.txt .
cp $SRC/VsAlertSettings-local.xml .
cp $SRC/watchdog-config-local.json .

popd > /dev/null
