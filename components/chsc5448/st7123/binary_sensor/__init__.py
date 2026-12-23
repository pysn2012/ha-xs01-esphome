import esphome.codegen as cg
from esphome.components import binary_sensor
import esphome.config_validation as cv
from esphome.const import CONF_INDEX

from .. import chsc5448_ns
from ..touchscreen import CHSC5448ButtonListener, CHSC5448Touchscreen

CONF_CHSC5448_ID = "chsc5448_id"

CHSC5448Button = chsc5448_ns.class_(
    "CHSC5448Button",
    binary_sensor.BinarySensor,
    cg.Component,
    CHSC5448ButtonListener,
    cg.Parented.template(CHSC5448Touchscreen),
)

CONFIG_SCHEMA = binary_sensor.binary_sensor_schema(CHSC5448Button).extend(
    {
        cv.GenerateID(CONF_CHSC5448_ID): cv.use_id(CHSC5448Touchscreen),
        cv.Optional(CONF_INDEX, default=0): cv.int_range(min=0, max=3),
    }
)


async def to_code(config):
    var = await binary_sensor.new_binary_sensor(config)
    await cg.register_component(var, config)
    await cg.register_parented(var, config[CONF_CHSC5448_ID])
    cg.add(var.set_index(config[CONF_INDEX]))