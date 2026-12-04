"""S'abonne aux distances FTM, calcule la position, la republie sur MQTT.

Usage : python locator.py [--log logs/session.csv]
"""
from __future__ import annotations

import argparse
import csv
import json
import time
from pathlib import Path

import numpy as np

from common import load_config, mqtt_client
from trilateration import locate


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--log", help="enregistre toutes les mesures brutes dans ce CSV")
    args = ap.parse_args()

    cfg = load_config()
    anchors = {k: np.array(v, dtype=float) for k, v in cfg["anchors"].items()}
    a, b = cfg["calibration"]["a"], cfg["calibration"]["b"]
    max_age = cfg.get("max_age_s", 3.0)
    latest: dict[str, dict[str, tuple[float, float]]] = {}  # tag -> ancre -> (d, t)

    writer = None
    if args.log:
        Path(args.log).parent.mkdir(parents=True, exist_ok=True)
        f = open(args.log, "a", newline="", encoding="utf-8")
        writer = csv.writer(f)
        if f.tell() == 0:
            writer.writerow(["t", "tag", "anchor", "dist_cm", "rtt_ns", "rssi"])

    def on_message(client, userdata, msg):
        try:
            data = json.loads(msg.payload)
            tag = msg.topic.split("/")[2]
        except (ValueError, IndexError):
            return
        now = time.time()
        if writer:
            writer.writerow([now, tag, data.get("anchor"), data.get("dist_cm"),
                             data.get("rtt_ns"), data.get("rssi")])
        anchor = data.get("anchor")
        if anchor not in anchors:
            return
        d = a * (data["dist_cm"] / 100.0) + b
        latest.setdefault(tag, {})[anchor] = (d, now)

        fresh = {k: v[0] for k, v in latest[tag].items() if now - v[1] <= max_age}
        if len(fresh) < 3:
            return
        names = sorted(fresh)
        pos, rms = locate(np.array([anchors[n] for n in names]),
                          np.array([fresh[n] for n in names]))
        out = {"x": round(float(pos[0]), 3), "y": round(float(pos[1]), 3),
               "residual": round(rms, 3), "anchors": len(names), "ts": now}
        client.publish(f"sae52/ftm/{tag}/position", json.dumps(out))
        print(tag, out)

    client = mqtt_client(cfg, "sae52-locator")
    client.on_message = on_message
    client.subscribe("sae52/ftm/+/distance")
    print("En écoute sur sae52/ftm/+/distance …")
    client.loop_forever()


if __name__ == "__main__":
    main()
