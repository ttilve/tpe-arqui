#!/bin/bash

# NOAUDIO=1 ./run.sh -> corre sin sonido

AUDIO=""
if [ "$NOAUDIO" != "1" ]; then
	if [ "$(uname)" == "Darwin" ]; then
		AUDIO="-audiodev coreaudio,id=audio0 -machine pcspk-audiodev=audio0"
	else
		AUDIO="-audiodev pa,id=audio0 -machine pcspk-audiodev=audio0"
	fi
fi

qemu-system-x86_64 -hda Image/x64BareBonesImage.qcow2 -m 512 $AUDIO
