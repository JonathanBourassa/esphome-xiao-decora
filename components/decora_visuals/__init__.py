"""Register the Decora display as a non-audio Sendspin visualizer."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import esp32, sendspin
from esphome.const import CONF_ID

DEPENDENCIES = ["sendspin"]
Visuals = cg.esphome_ns.namespace("decora_visuals").class_("Visuals")


def _visualizer(config):
    sendspin.request_visualizer_support()
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema({
        cv.GenerateID(): cv.declare_id(Visuals),
        cv.Required("hub"): cv.use_id(sendspin.SendspinHub),
        cv.Optional("server", default=""): cv.string_strict,
        cv.Optional("token", default=""): cv.sensitive(cv.string_strict),
    }),
    _visualizer,
)


async def to_code(config):
    esp32.add_idf_component(name="espressif/esp_websocket_client", ref="1.9.0")
    hub = await cg.get_variable(config["hub"])
    var = cg.new_Pvariable(config[CONF_ID])
    cg.add(var.configure(hub, config["server"], config["token"]))
