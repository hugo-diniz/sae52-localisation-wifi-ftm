"""Chargement de la config et création du client MQTT (TLS)."""
from __future__ import annotations

import ssl
from pathlib import Path

import paho.mqtt.client as mqtt
import yaml

HERE = Path(__file__).resolve().parent


def load_config(path: str | Path = HERE / "config.yaml") -> dict:
    with open(path, encoding="utf-8") as f:
        return yaml.safe_load(f)


def mqtt_client(cfg: dict, client_id: str) -> mqtt.Client:
    m = cfg["mqtt"]
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=client_id)
    client.username_pw_set(m["username"], m["password"])
    ca = (HERE / m["ca_cert"]).resolve()
    client.tls_set(ca_certs=str(ca), tls_version=ssl.PROTOCOL_TLS_CLIENT)
    client.connect(m["host"], int(m["port"]))
    return client
