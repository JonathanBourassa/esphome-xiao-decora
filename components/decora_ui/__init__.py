"""XIAO Decora display and private fallback hotspot."""

import esphome.codegen as cg
import esphome.config_validation as cv
import esphome.final_validate as fv
from esphome.components import wifi
from esphome.components.noise import static_encryption_key
from esphome.core import CORE, CoroPriority, coroutine_with_priority

DEPENDENCIES = ["wifi", "lvgl", "event"]
CONFIG_SCHEMA = cv.Schema({
    cv.Required("radio_id"): cv.use_id(wifi.WiFiComponent),
    cv.Optional("manage_ota", default=False): cv.boolean,
})


def _secure_ota(config):
    """Use ESPHome's native OTA auth before and after HA provisions the API."""
    if not config["manage_ota"]:
        return
    full = fv.full_config.get()
    api = full.get("api") or {}
    if "encryption" not in api:
        raise cv.Invalid("Decora requires API encryption")
    key = static_encryption_key(api)
    for ota in full.get("ota", []):
        if ota["platform"] != "esphome" or "encryption" in ota:
            continue
        if ota.get("password"):
            raise cv.Invalid("Set manage_ota to false to supply your own OTA password")
        if key:
            # A keyed Builder install uses the same native encrypted transport as the API.
            ota.pop("password", None)
            ota["encryption"] = {"key": key}
        elif "password" not in ota:
            raise cv.Invalid('Include password: "" to enable runtime OTA protection')


FINAL_VALIDATE_SCHEMA = _secure_ota


@coroutine_with_priority(CoroPriority.WEB_SERVER_OTA)
async def to_code(config):
    # Run after Wi-Fi and native OTA codegen, before safe mode and radio startup.
    radio = await cg.get_variable(config["radio_id"])
    cg.add(cg.RawStatement(
        f"{{ auto ap = {radio}->get_ap(); ap.set_password(decora::setup_password()); "
        f"{radio}->set_ap(ap); }}"
    ))
    if config["manage_ota"]:
        for ota in CORE.config.get("ota", []):
            if ota["platform"] == "esphome" and "encryption" not in ota:
                # Protect the plaintext listener with a separate, unknown random
                # password. Home Assistant's provisioned key enables encrypted OTA.
                server = await cg.get_variable(ota["id"])
                cg.add(server.set_auth_password(cg.RawExpression("decora::boot_password()")))
