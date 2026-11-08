#!/bin/bash

# ./compile.sh        -> solo compila
# ./compile.sh run    -> compila y corre

CONTAINER=tps
PROJECT_PATH=/root/tpe

docker start "$CONTAINER" > /dev/null || exit 1

docker exec "$CONTAINER" bash -c "cd $PROJECT_PATH && make clean > /dev/null && make all" || {
	echo "*** Error de compilacion ***"
	exit 1
}

echo "*** Compilacion OK ***"

if [ "$1" == "run" ]; then
	./run.sh
fi