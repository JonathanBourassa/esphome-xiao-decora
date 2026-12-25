"""XIAO Decora display and private fallback hotspot."""
import secrets

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import wifi
from esphome.core import CoroPriority, coroutine_with_priority

DEPENDENCIES = ["wifi", "lvgl", "event"]
CONFIG_SCHEMA = cv.Schema({cv.Required("radio_id"): cv.use_id(wifi.WiFiComponent)})


@coroutine_with_priority(CoroPriority.NETWORK_SERVICES)
async def to_code(config):
    # Use the same per-build password for the AP and the on-screen QR.
    # Install it after Wi-Fi setup codegen and before the safe mode branch.
    radio = await cg.get_variable(config["radio_id"])
    cg.add_define("DECORA_AP_PASSWORD", secrets.token_urlsafe(15))
    cg.add(cg.RawStatement(
        f"{{ auto ap = {radio}->get_ap(); ap.set_password(DECORA_AP_PASSWORD); "
        f"{radio}->set_ap(ap); }}"
    ))
