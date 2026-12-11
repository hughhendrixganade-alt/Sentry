from ultralytics import YOLO

import cv2

import requests

model = YOLO('yolo11n.pt')

error_x = 160
error_y = 120

results = model.predict(show=True, source='http://192.168.100.244:81/stream', classes=[0], imgsz=320, stream=True,)
for result in results:
    for box in result.boxes:
        x1, y1, x2, y2 = map(int, box.xyxy[0])

        center_x = (x1 + x2) // 2
        center_y = (y1 + y2) // 2


e_x = center_x - error_x
e_y = center_y - error_y

print(e_x, e_y)

if len(result.boxes) > 0:
    found = 1
else:
    found = 0

requests.get(url='http://192.168.100.1/coordinates', params={'x': center_x, 'y': center_y, 'ex': e_x, 'ey': e_y, 'found': found})
