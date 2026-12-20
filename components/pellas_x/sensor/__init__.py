import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import sensor
from esphome.const import (
    CONF_ID,
    CONF_TYPE,
    DEVICE_CLASS_ENERGY,
    DEVICE_CLASS_POWER,
    DEVICE_CLASS_TEMPERATURE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    ICON_COUNTER,
    ICON_FAN,
    ICON_THERMOMETER,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_CELSIUS,
    UNIT_KILOWATT,
    UNIT_KILOWATT_HOURS,
    UNIT_PERCENT,
    UNIT_SECOND,
)

from .. import CONF_PELLAS_X_ID, PELLAS_X_CHILD_SCHEMA, pellas_x_ns

DEPENDENCIES = ["pellas_x"]

PellasXSensor = pellas_x_ns.class_("PellasXSensor", sensor.Sensor)
PellasXSensorType = pellas_x_ns.enum("PellasXSensorType")

ICON_SCREW = "mdi:screw-lag"
ICON_FIRE = "mdi:fire"

TYPES = {
    "temp_eau": (
        PellasXSensorType.SENSOR_TEMP_EAU,
        sensor.sensor_schema(
            PellasXSensor,
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
            icon="mdi:water-thermometer",
        ),
    ),
    "temp_ct4": (
        PellasXSensorType.SENSOR_TEMP_CT4,
        sensor.sensor_schema(
            PellasXSensor,
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
            icon=ICON_THERMOMETER,
        ),
    ),
    "flamme": (
        PellasXSensorType.SENSOR_FLAMME,
        sensor.sensor_schema(
            PellasXSensor,
            unit_of_measurement=UNIT_PERCENT,
            accuracy_decimals=0,
            state_class=STATE_CLASS_MEASUREMENT,
            icon=ICON_FIRE,
        ),
    ),
    "puissance": (
        PellasXSensorType.SENSOR_PUISSANCE,
        sensor.sensor_schema(
            PellasXSensor,
            unit_of_measurement=UNIT_KILOWATT,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_POWER,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
    ),
    "ventilateur": (
        PellasXSensorType.SENSOR_VENTILATEUR,
        sensor.sensor_schema(
            PellasXSensor,
            unit_of_measurement=UNIT_PERCENT,
            accuracy_decimals=0,
            state_class=STATE_CLASS_MEASUREMENT,
            icon=ICON_FAN,
        ),
    ),
    "trames": (
        PellasXSensorType.SENSOR_TRAMES,
        sensor.sensor_schema(
            PellasXSensor,
            accuracy_decimals=0,
            state_class=STATE_CLASS_TOTAL_INCREASING,
            icon=ICON_COUNTER,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    ),
    "vis1_runtime": (
        PellasXSensorType.SENSOR_VIS1_RUNTIME,
        sensor.sensor_schema(
            PellasXSensor,
            unit_of_measurement=UNIT_SECOND,
            accuracy_decimals=0,
            state_class=STATE_CLASS_TOTAL_INCREASING,
            icon=ICON_SCREW,
        ),
    ),
    "conso_kg": (
        PellasXSensorType.SENSOR_CONSO_KG,
        sensor.sensor_schema(
            PellasXSensor,
            unit_of_measurement="kg",
            accuracy_decimals=2,
            state_class=STATE_CLASS_TOTAL_INCREASING,
            icon="mdi:weight-kilogram",
        ),
    ),
    "energie_kwh": (
        PellasXSensorType.SENSOR_ENERGIE_KWH,
        sensor.sensor_schema(
            PellasXSensor,
            unit_of_measurement=UNIT_KILOWATT_HOURS,
            accuracy_decimals=2,
            device_class=DEVICE_CLASS_ENERGY,
            state_class=STATE_CLASS_TOTAL_INCREASING,
        ),
    ),
    "debit_instantane": (
        PellasXSensorType.SENSOR_DEBIT_INSTANTANE,
        sensor.sensor_schema(
            PellasXSensor,
            unit_of_measurement="kg/h",
            accuracy_decimals=1,
            state_class=STATE_CLASS_MEASUREMENT,
            icon=ICON_SCREW,
        ),
    ),
}

CONFIG_SCHEMA = cv.typed_schema(
    {
        name: schema.extend(PELLAS_X_CHILD_SCHEMA)
        for name, (_, schema) in TYPES.items()
    },
    key=CONF_TYPE,
    lower=True,
)


async def to_code(config):
    var = await sensor.new_sensor(config)
    parent = await cg.get_variable(config[CONF_PELLAS_X_ID])
    await cg.register_parented(var, parent)
    cg.add(parent.set_sensor(TYPES[config[CONF_TYPE]][0], var))
