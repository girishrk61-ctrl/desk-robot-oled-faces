"""Desk robot - Step 1: detect your mood with the webcam (no Arduino needed yet).
Run:  python face_test.py
Keys: c = calibrate again, q = quit
"""
import time
from collections import deque
import cv2
import mediapipe as mp

# ---- face landmark numbers (MediaPipe FaceMesh) ----
L_MOUTH, R_MOUTH, UP_LIP, LOW_LIP = 61, 291, 13, 14
L_CHEEK, R_CHEEK, FOREHEAD, CHIN = 234, 454, 10, 152
L_EYE = (159, 145, 33, 133)    # top, bottom, outer corner, inner corner
R_EYE = (386, 374, 362, 263)
L_BROW, R_BROW = 105, 334


def dist(a, b):
    return ((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) ** 0.5


def measure(p):
    """p = list of (x, y) points. Returns numbers that describe the face."""
    fw = dist(p[L_CHEEK], p[R_CHEEK])
    fh = dist(p[FOREHEAD], p[CHIN])
    lip_mid_y = (p[UP_LIP][1] + p[LOW_LIP][1]) / 2
    corner_y = (p[L_MOUTH][1] + p[R_MOUTH][1]) / 2

    def ear(e):
        return dist(p[e[0]], p[e[1]]) / dist(p[e[2]], p[e[3]])

    return {
        "smile_w": dist(p[L_MOUTH], p[R_MOUTH]) / fw,   # mouth width
        "lift": (lip_mid_y - corner_y) / fh,            # mouth corners going up
        "open": dist(p[UP_LIP], p[LOW_LIP]) / fh,       # mouth open
        "ear": (ear(L_EYE) + ear(R_EYE)) / 2,           # eye openness
        "brow": (dist(p[L_BROW], p[L_EYE[0]]) + dist(p[R_BROW], p[R_EYE[0]])) / 2 / fh,
    }


def decide(m, base, closed_for):
    """Returns one of: awake, smiling, sleepy, excited."""
    if m["ear"] < base["ear"] * 0.6 and closed_for > 1.0:
        return "sleepy"
    if m["open"] > base["open"] + 0.045 and m["brow"] > base["brow"] * 1.10:
        return "excited"
    if m["smile_w"] > base["smile_w"] * 1.10 or m["lift"] > base["lift"] + 0.012:
        return "smiling"
    return "awake"


def main():
    face = mp.solutions.face_mesh.FaceMesh(max_num_faces=1, refine_landmarks=True,
                                           min_detection_confidence=0.5, min_tracking_confidence=0.5)
    cap = cv2.VideoCapture(0, cv2.CAP_DSHOW)
    if not cap.isOpened():
        print("Cannot open the camera. Close other apps that use it and try again.")
        return
    base, samples = None, []
    recent = deque(maxlen=6)
    mood, shown = "awake", "awake"
    eyes_closed_since = None
    print("Keep a NEUTRAL face for 2 seconds...")
    while True:
        ok, frame = cap.read()
        if not ok:
            break
        frame = cv2.flip(frame, 1)
        h, w = frame.shape[:2]
        res = face.process(cv2.cvtColor(frame, cv2.COLOR_BGR2RGB))
        info = ""
        if res.multi_face_landmarks:
            lm = res.multi_face_landmarks[0].landmark
            p = [(l.x * w, l.y * h) for l in lm]
            m = measure(p)
            if base is None:
                samples.append(m)
                info = f"Calibrating... keep a neutral face ({len(samples)}/45)"
                if len(samples) >= 45:
                    base = {k: sum(s[k] for s in samples) / len(samples) for k in m}
                    print("Ready! Try: smile, open mouth + raise eyebrows, close eyes for 2 seconds.")
            else:
                if m["ear"] < base["ear"] * 0.6:
                    eyes_closed_since = eyes_closed_since or time.time()
                else:
                    eyes_closed_since = None
                closed_for = time.time() - eyes_closed_since if eyes_closed_since else 0
                recent.append(decide(m, base, closed_for))
                top = max(set(recent), key=recent.count)
                if recent.count(top) >= 4:
                    mood = top
                if mood != shown:
                    shown = mood
                    print("Mood:", shown)
                info = f"smile {m['smile_w']/base['smile_w']:.2f}  open {m['open']:.3f}  eyes {m['ear']/base['ear']:.2f}  brow {m['brow']/base['brow']:.2f}"
            for i in (L_MOUTH, R_MOUTH, UP_LIP, LOW_LIP, L_EYE[0], L_EYE[1], R_EYE[0], R_EYE[1], L_BROW, R_BROW):
                cv2.circle(frame, (int(p[i][0]), int(p[i][1])), 3, (0, 255, 0), -1)
        else:
            info = "No face found - look at the camera"
        cv2.putText(frame, "Mood: " + (shown if base else "..."), (20, 50), cv2.FONT_HERSHEY_SIMPLEX, 1.4, (0, 255, 255), 3)
        cv2.putText(frame, info, (20, h - 20), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 255, 255), 2)
        cv2.imshow("Desk robot - mood test (c = calibrate, q = quit)", frame)
        key = cv2.waitKey(1) & 0xFF
        if key == ord("q"):
            break
        if key == ord("c"):
            base, samples = None, []
            print("Keep a NEUTRAL face for 2 seconds...")
    cap.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
