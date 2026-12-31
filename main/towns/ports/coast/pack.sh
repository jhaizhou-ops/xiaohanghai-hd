#!/bin/zsh
set -euo pipefail
cd "${0:A:h}"
for name in north{1,2,3} south{1,2,3} cape1 coral1 souk{1,2,3} twin jetty monsoon konkan{1,2,3} strait{1,2} roadstead indies1 mainland1 karst min{1,2,3} pine wa{1,2} belfry steeple sienna watchtower willow stonebridge cove ridge;do
 ffmpeg -y -loglevel error -i $name.png -vf scale=1672:941 -pix_fmt rgba -f rawvideo $name.rgba
done
../../../../.venv/bin/python -B boats.py
zsh pendants.sh
../../../../.venv/bin/python -B stock.py 装
../../../../.venv/bin/python -B index.py
../../../../.venv/bin/python -B kinds.py
