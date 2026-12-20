import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import text_sensor
from esphome.const import CONF_TYPE, ENTITY_CATEGORY_DIAGNOSTIC

from .. import CONF_PELLAS_X_ID, PELLAS_X_CHILD_SCHEMA, pellas_x_ns

DEPENDENCIES = ["pellas_x"]

PellasXTextSensor = pellas_x_ns.class_("PellasXTextSensor", text_sensor.TextSensor)
PellasXTextSensorType = pellas_x_ns.enum("PellasXTextSensorType")

ICON_SWITCH = "mdi:electric-switch"

TYPES = {
    "phase": (
        PellasXTextSensorType.TEXT_PHASE,
        text_sensor.text_sensor_schema(PellasXTextSensor, icon="mdi:progress-clock"),
    ),
    "sorties": (
        PellasXTextSensorType.TEXT_SORTIES,
        text_sensor.text_sensor_schema(
            PellasXTextSensor, icon=ICON_SWITCH, entity_category=ENTITY_CATEGORY_DIAGNOSTIC
        ),
    ),
    "sorties_44": (
        PellasXTextSensorType.TEXT_SORTIES_44,
        text_sensor.text_sensor_schema(
            PellasXTextSensor, icon=ICON_SWITCH, entity_category=ENTITY_CATEGORY_DIAGNOSTIC
        ),
    ),
    "etat": (
        PellasXTextSensorType.TEXT_ETAT,
        text_sensor.text_sensor_schema(PellasXTextSensor, icon="mdi:fire"),
    ),
}

CONFIG_SCHEMA = cv.typed_schema(
    {name: schema.extend(PELLAS_X_CHILD_SCHEMA) for name, (_, schema) in TYPES.items()},
    key=CONF_TYPE,
    lower=True,
)


async def to_code(config):
    var = await text_sensor.new_text_sensor(config)
    parent = await cg.get_variable(config[CONF_PELLAS_X_ID])
    await cg.register_parented(var, parent)
    cg.add(parent.set_text_sensor(TYPES[config[CONF_TYPE]][0], var))
