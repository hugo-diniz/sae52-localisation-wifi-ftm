"""Affichage en direct : ancres, cercles de distance et position estimée."""
from __future__ import annotations

import json
import threading

import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

from common import load_config, mqtt_client

cfg = load_config()
anchors = cfg["anchors"]
state = {"dist": {}, "pos": {}}
lock = threading.Lock()


def on_message(client, userdata, msg):
    try:
        data = json.loads(msg.payload)
    except ValueError:
        return
    tag = msg.topic.split("/")[2]
    with lock:
        if msg.topic.endswith("/distance"):
            state["dist"][data.get("anchor")] = data["dist_cm"] / 100.0
        else:
            state["pos"][tag] = (data["x"], data["y"], data.get("residual", 0))


client = mqtt_client(cfg, "sae52-viz")
client.on_message = on_message
client.subscribe([("sae52/ftm/+/distance", 0), ("sae52/ftm/+/position", 0)])
client.loop_start()

fig, ax = plt.subplots(figsize=(7, 6))
W, H = cfg.get("room", [6, 5])


def draw(_):
    ax.clear()
    ax.set_xlim(-1, W + 1)
    ax.set_ylim(-1, H + 1)
    ax.set_aspect("equal")
    ax.grid(alpha=0.3)
    ax.add_patch(plt.Rectangle((0, 0), W, H, fill=False, ls="--", color="grey"))
    with lock:
        for name, (x, y) in anchors.items():
            ax.plot(x, y, "s", color="tab:blue", ms=10)
            label = name
            d = state["dist"].get(name)
            if d is not None:
                ax.add_patch(plt.Circle((x, y), d, fill=False, color="tab:blue", alpha=0.4))
                label += f"  {d:.2f} m"
            ax.annotate(label, (x, y), textcoords="offset points", xytext=(8, 8))
        for tag, (x, y, r) in state["pos"].items():
            ax.plot(x, y, "o", color="tab:red", ms=12)
            ax.annotate(f"{tag} ({x:.2f}, {y:.2f}) ±{r:.2f}", (x, y),
                        textcoords="offset points", xytext=(8, -14), color="tab:red")
    ax.set_title("SAE52 – Localisation Wi-Fi FTM")
    ax.set_xlabel("x (m)")
    ax.set_ylabel("y (m)")


anim = FuncAnimation(fig, draw, interval=300, cache_frame_data=False)
plt.show()
