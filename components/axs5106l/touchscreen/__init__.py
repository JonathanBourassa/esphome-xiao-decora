import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import touchscreen, i2c

DEPENDENCIES = ["i2c"]
Touch = cg.esphome_ns.namespace("axs5106l").class_(
    "AXS5106L", touchscreen.Touchscreen, i2c.I2CDevice
)
CONFIG_SCHEMA = (
    touchscreen.touchscreen_schema("20ms")
    .extend({cv.GenerateID(): cv.declare_id(Touch)})
    .extend(i2c.i2c_device_schema(0x63))
)


async def to_code(config):
    var = cg.new_Pvariable(config["id"])
    await touchscreen.register_touchscreen(var, config)
    await i2c.register_i2c_device(var, config)
