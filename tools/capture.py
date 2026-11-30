"""Guided photo capture for the RC car sensor mount.

Usage:  python capture.py <name> [camera] [from=N]

  from=N   start a shot list at photo N (to carry on after stopping part-way).

  <name>   a shot list (see SHOT_LISTS below, e.g. "mount") or any part name.
           A shot list walks through its own photos one by one.
           A part name gives the 3 standard angles.
           Either way, after the guided photos you can keep taking extra ones.
  camera   defaults to DroidCam on the phone. Pass 0 or 1 for a laptop webcam,
           or another URL.

Keys:   SPACE = take the photo     S = skip this one     R = redo the last one
        Q / ESC = finish
Photos are saved in 3d-models/photos (ignored by git).
"""
import os
import sys

import cv2

DROIDCAM_URL = "http://192.168.0.88:4747/video"

STANDARD = [
    ("top", "Top view", "Part flat on the table, camera straight above."),
    ("side", "Side view", "Long edge facing the camera, to show thickness."),
    ("end", "End view", "The wire / connector end facing the camera."),
]

# Shot lists: (file tag, title, what to photograph)
SHOT_LISTS = {
    "rear": [
        ("rear_top", "Rear of the car, from above",
         "Camera straight above the two rear holes. Whole rear deck in frame, ruler lying across the holes."),
        ("rear_holes_caliper", "Rear hole spacing",
         "Caliper across the two rear holes with the reading visible."),
        ("rear_side", "Rear of the car, from the side",
         "Camera level with the deck. Show the raised section next to the holes, ruler upright beside it."),
        ("rear_raised_height", "Height of the raised section",
         "Caliper or ruler showing how far the raised section stands above the surface the holes are in."),
        ("rear_raised_distance", "Hole line to the raised section",
         "Caliper or ruler from the centre of a hole to the start of the raised section. This is the 45 mm."),
        ("rear_behind", "Space behind the holes",
         "Ruler from the hole line to the back edge of the car, and anything that sticks up there."),
    ],
    "mount": [
        ("car_front_top", "Front of the car, from above",
         "Camera straight above the front of the car. Ruler lying beside the attachment holes."),
        ("car_front_side", "Front of the car, from the side",
         "Wheels on the table. Camera level with the car. Ruler standing upright next to the attachment surface, zero on the table."),
        ("car_front_face", "Front of the car, head-on",
         "Camera low, looking at the nose. Ruler upright under the front, to show ground clearance."),
        ("car_underside_front", "Underside at the front",
         "Car upside down, camera straight above the front end. Ruler in frame."),
        ("car_holes_caliper", "Attachment hole spacing",
         "Caliper or ruler across two attachment holes, centre to centre. Reading visible."),
        ("car_screw", "One attachment screw",
         "A screw on the table next to the caliper or ruler, side-on. Thread and length visible."),
        ("car_wheels_lock", "Front wheels at full lock",
         "Camera straight above. Turn the wheels fully one way by hand. Ruler across between the tyres."),
        ("car_rear_top", "Rear of the car, from above",
         "Where the ESP32 will sit. Ruler in frame. Show the car's circuit board if you can."),
        ("ir_top", "IR sensor, from above",
         "Board flat, parts up, LEDs pointing right. Ruler along the long edge."),
        ("ir_side", "IR sensor, from the side",
         "Long edge facing the camera, ruler behind. Show how far the LEDs and pins stick out."),
        ("colour_top", "Colour sensor, LED side up",
         "Board flat, LEDs up. Ruler along the long edge."),
        ("colour_side", "Colour sensor, from the side",
         "Edge-on, ruler behind. Show the LED height and which side the pins come out."),
        ("colour_underside", "Colour sensor, other side",
         "Board flipped over. Ruler in frame. Pin labels readable if possible."),
        ("esp_top", "ESP32 board, from above",
         "Board flat, ruler along the long edge. USB socket visible."),
    ],
}


def wrap(text, font, scale, thick, max_w):
    lines, cur = [], ""
    for word in text.split():
        trial = (cur + " " + word).strip()
        if cv2.getTextSize(trial, font, scale, thick)[0][0] <= max_w or not cur:
            cur = trial
        else:
            lines.append(cur)
            cur = word
    if cur:
        lines.append(cur)
    return lines


def draw_overlay(view, counter, title, hint, last_saved):
    font = cv2.FONT_HERSHEY_SIMPLEX
    h, w = view.shape[:2]
    k = max(w / 1280.0, 0.6)
    hint_lines = wrap(hint, font, 0.62 * k, 1, w - 28)
    top_h = int((54 + 26 * len(hint_lines) + 10) * k)
    band = view.copy()
    cv2.rectangle(band, (0, 0), (w, top_h), (0, 0, 0), -1)
    cv2.rectangle(band, (0, h - int(44 * k)), (w, h), (0, 0, 0), -1)
    cv2.addWeighted(band, 0.72, view, 0.28, 0, view)
    cv2.putText(view, "%s   %s" % (counter, title), (14, int(34 * k)), font, 0.85 * k, (255, 255, 255), 2, cv2.LINE_AA)
    y = int(62 * k)
    for line in hint_lines:
        cv2.putText(view, line, (14, y), font, 0.62 * k, (120, 230, 255), 1, cv2.LINE_AA)
        y += int(26 * k)
    keys = "SPACE = shoot    S = skip    R = redo last    Q = finish"
    cv2.putText(view, keys, (14, h - int(15 * k)), font, 0.6 * k, (160, 255, 160), 1, cv2.LINE_AA)
    if last_saved:
        txt = "saved: " + os.path.basename(last_saved)
        tw = cv2.getTextSize(txt, font, 0.55 * k, 1)[0][0]
        cv2.putText(view, txt, (w - tw - 14, h - int(15 * k)), font, 0.55 * k, (200, 200, 200), 1, cv2.LINE_AA)
    return view


def main():
    args = [x for x in sys.argv[1:] if not x.lower().startswith("from=")]
    start = next((int(x[5:]) for x in sys.argv[1:] if x.lower().startswith("from=")), 1)
    name = args[0] if len(args) > 0 else "part"
    source = args[1] if len(args) > 1 else DROIDCAM_URL
    out_dir = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "3d-models", "photos")
    os.makedirs(out_dir, exist_ok=True)
    shots = SHOT_LISTS.get(name.lower(), STANDARD)
    numbered = name.lower() in SHOT_LISTS

    local = source.isdigit()
    if local:
        cap = cv2.VideoCapture(int(source), cv2.CAP_DSHOW)
        cap.set(cv2.CAP_PROP_FRAME_WIDTH, 1920)
        cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 1080)
    else:
        cap = cv2.VideoCapture(source)
    if not cap.isOpened():
        print("Could not open camera '%s'. Is DroidCam running on the phone, on the same Wi-Fi? "
              "For the laptop webcam use: python capture.py %s 0" % (source, name))
        return 1

    cv2.namedWindow("Capture", cv2.WINDOW_NORMAL)
    i = max(0, min(start - 1, len(shots)))   # index of the current shot; past the list = extra shots
    history = []     # (index, path or None) so R can undo a shot or a skip
    extra = 0
    last_saved = None
    while True:
        ok, frame = cap.read()
        if not ok:
            print("Camera stopped sending frames.")
            break
        if i < len(shots):
            tag, title, hint = shots[i]
            counter = "%d / %d" % (i + 1, len(shots))
        else:
            tag = "extra_%02d" % (extra + 1)
            title = "Extra photo %d" % (extra + 1)
            hint = "Guided photos are done. Take anything else worth showing, or press Q to finish."
            counter = "+%d" % (extra + 1)
        view = cv2.flip(frame, 1) if local else frame.copy()   # mirror only the laptop webcam preview
        cv2.imshow("Capture", draw_overlay(view, counter, title, hint, last_saved))
        key = cv2.waitKey(30) & 0xFF
        if key in (ord("q"), ord("Q"), 27):
            break
        if key in (ord("r"), ord("R")) and history:
            idx, path = history.pop()
            if path and os.path.exists(path):
                os.remove(path)
            if idx >= len(shots):
                extra -= 1
            i = idx
            last_saved = next((p for _, p in reversed(history) if p), None)
        elif key in (ord("s"), ord("S")) and i < len(shots):
            history.append((i, None))
            i += 1
        elif key == 32:
            fname = ("%s_%02d_%s.jpg" % (name, i + 1, tag)) if numbered else ("%s_%s.jpg" % (name, tag))
            path = os.path.join(out_dir, fname)
            cv2.imwrite(path, frame, [cv2.IMWRITE_JPEG_QUALITY, 95])
            print("saved", path)
            history.append((i, path))
            last_saved = path
            if i >= len(shots):
                extra += 1
            else:
                i += 1

    cap.release()
    cv2.destroyAllWindows()
    saved = [p for _, p in history if p]
    skipped = [shots[idx][0] for idx, p in history if p is None]
    print("%d photo(s) saved in %s" % (len(saved), out_dir))
    if skipped:
        print("skipped:", ", ".join(skipped))
    return 0


if __name__ == "__main__":
    sys.exit(main())
