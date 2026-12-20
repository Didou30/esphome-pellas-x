import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor
from esphome.const import CONF_TYPE, ICON_FAN

from .. import CONF_PELLAS_X_ID, PELLAS_X_CHILD_SCHEMA, pellas_x_ns

DEPENDENCIES = ["pellas_x"]

PellasXBinarySensor = pellas_x_ns.class_("PellasXBinarySensor", binary_sensor.BinarySensor)
PellasXBinarySensorType = pellas_x_ns.enum("PellasXBinarySensorType")

ICON_SCREW = "mdi:screw-lag"

TYPES = {
    "vis1": (
        PellasXBinarySensorType.BINARY_VIS1,
        binary_sensor.binary_sensor_schema(PellasXBinarySensor, icon=ICON_SCREW),
    ),
    "vis2": (
        PellasXBinarySensorType.BINARY_VIS2,
        binary_sensor.binary_sensor_schema(PellasXBinarySensor, icon=ICON_SCREW),
    ),
    "bougie": (
        PellasXBinarySensorType.BINARY_BOUGIE,
        binary_sensor.binary_sensor_schema(PellasXBinarySensor, icon="mdi:fire-circle"),
    ),
    "ventilateur": (
        PellasXBinarySensorType.BINARY_VENTILATEUR,
        binary_sensor.binary_sensor_schema(PellasXBinarySensor, icon=ICON_FAN),
    ),
}

CONFIG_SCHEMA = cv.typed_schema(
    {name: schema.extend(PELLAS_X_CHILD_SCHEMA) for name, (_, schema) in TYPES.items()},
    key=CONF_TYPE,
    lower=True,
)


async def to_code(config):
    var = await binary_sensor.new_binary_sensor(config)
    parent = await cg.get_variable(config[CONF_PELLAS_X_ID])
    await cg.register_parented(var, parent)
    cg.add(parent.set_binary_sensor(TYPES[config[CONF_TYPE]][0], var))
