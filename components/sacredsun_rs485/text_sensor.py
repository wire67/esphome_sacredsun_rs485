import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.const import CONF_TYPE
from . import SacredSunSensor, CONF_PACK
from .flags import CATEGORY_ID, CAT_ALARM, CAT_PROTECTION, CAT_FAULT

CONF_SACREDSUN_ID = "sacredsun_rs485_id"

# type -> category of flags that get listed ("none" when nothing is active)
TEXT_TYPES = {
    "alarms": CAT_ALARM,
    "protections": CAT_PROTECTION,
    "faults": CAT_FAULT,
}

CONFIG_SCHEMA = text_sensor.text_sensor_schema().extend(
    {
        cv.GenerateID(CONF_SACREDSUN_ID): cv.use_id(SacredSunSensor),
        cv.Required(CONF_PACK): cv.int_range(min=0, max=8),
        cv.Required(CONF_TYPE): cv.one_of(*TEXT_TYPES, lower=True),
    }
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_SACREDSUN_ID])
    var = await text_sensor.new_text_sensor(config)
    cat = CATEGORY_ID[TEXT_TYPES[config[CONF_TYPE]]]
    cg.add(parent.add_text_sensor(config[CONF_PACK], cat, var))
