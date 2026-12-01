import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from esphome.const import (
    CONF_TYPE,
    DEVICE_CLASS_CONNECTIVITY,
    DEVICE_CLASS_PROBLEM,
    ENTITY_CATEGORY_DIAGNOSTIC,
)
from . import SacredSunSensor, CONF_PACK
from .flags import FLAGS, CATEGORY_ID, CAT_ALARM, CAT_PROTECTION, CAT_FAULT, CAT_STATUS

CONF_SACREDSUN_ID = "sacredsun_rs485_id"

TYPE_ONLINE = "online"
# "any alarm / protection / fault of this pack is active"
GROUP_TYPES = {
    "alarm_any": CAT_ALARM,
    "protection_any": CAT_PROTECTION,
    "fault_any": CAT_FAULT,
}

_BASE = {
    cv.GenerateID(CONF_SACREDSUN_ID): cv.use_id(SacredSunSensor),
    cv.Required(CONF_PACK): cv.int_range(min=0, max=8),
}


def _problem_schema():
    return binary_sensor.binary_sensor_schema(device_class=DEVICE_CLASS_PROBLEM).extend(_BASE)


def _status_schema():
    return binary_sensor.binary_sensor_schema().extend(_BASE)


_SCHEMAS = {
    TYPE_ONLINE: binary_sensor.binary_sensor_schema(
        device_class=DEVICE_CLASS_CONNECTIVITY,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ).extend(_BASE)
}
for _name in GROUP_TYPES:
    _SCHEMAS[_name] = _problem_schema()
for _name, _cat in FLAGS:
    _SCHEMAS[_name] = _status_schema() if _cat == CAT_STATUS else _problem_schema()

# `type` is optional and defaults to "online", so existing configs keep working.
CONFIG_SCHEMA = cv.typed_schema(_SCHEMAS, key=CONF_TYPE, default_type=TYPE_ONLINE)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_SACREDSUN_ID])
    var = await binary_sensor.new_binary_sensor(config)
    sensor_type = config[CONF_TYPE]
    pack = config[CONF_PACK]
    if sensor_type == TYPE_ONLINE:
        cg.add(parent.set_online_sensor(pack, var))
    elif sensor_type in GROUP_TYPES:
        cg.add(parent.add_group_sensor(pack, CATEGORY_ID[GROUP_TYPES[sensor_type]], var))
    else:
        cg.add(parent.add_flag_sensor(pack, sensor_type, var))
