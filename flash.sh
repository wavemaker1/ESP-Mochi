#!/bin/zsh
# 연결된 보드에 펌웨어를 올리고, 올린 뒤 재부팅 반복이 없는지 확인한다.
cd "$(dirname "$0")"
setopt nullglob

wait_port() { for _ in {1..100}; do [[ -n $(echo /dev/cu.usbmodem*) ]] && return 0; sleep 0.1; done; return 1; }

for try in {1..8}; do
  wait_port || { echo "보드를 찾을 수 없습니다."; exit 1; }
  out=$(pio run -t upload 2>&1)
  if [[ $out == *SUCCESS* ]]; then
    echo "$out" | grep -m1 "MAC:"
    echo "업로드 성공 (시도 $try)"
    sleep 3
    drops=0
    for _ in {1..40}; do [[ -z $(echo /dev/cu.usbmodem*) ]] && ((drops++)); sleep 0.2; done
    (( drops == 0 )) && echo "8초간 연결 안정적" || echo "경고: 업로드 후에도 연결이 끊김 (${drops}회)"
    exit 0
  fi
  echo "시도 $try 실패: $(echo "$out" | grep -m1 -E 'fatal|FAILED')"
done
exit 1
