import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number
from esphome.const import CONF_INITIAL_VALUE, CONF_MAX_VALUE, CONF_MIN_VALUE, CONF_STEP

from .. import CONF_PELLAS_X_ID, PELLAS_X_CHILD_SCHEMA, pellas_x_ns

DEPENDENCIES = ["pellas_x"]

PellasXDebitNumber = pellas_x_ns.class_(
    "PellasXDebitNumber", number.Number, cg.Component
)

CONFIG_SCHEMA = (
    number.number_schema(
        PellasXDebitNumber,
        unit_of_measurement="kg/h",
        icon="mdi:screw-lag",
    )
    .extend(
        {
            cv.Optional(CONF_MIN_VALUE, default=1.0): cv.float_,
            cv.Optional(CONF_MAX_VALUE, default=30.0): cv.float_,
            cv.Optional(CONF_STEP, default=0.1): cv.positive_float,
            cv.Optional(CONF_INITIAL_VALUE, default=2.5): cv.float_,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(PELLAS_X_CHILD_SCHEMA)
)


async def to_code(config):
    var = await number.new_number(
        config,
        min_value=config[CONF_MIN_VALUE],
        max_value=config[CONF_MAX_VALUE],
        step=config[CONF_STEP],
    )
    await cg.register_component(var, config)
    parent = await cg.get_variable(config[CONF_PELLAS_X_ID])
    await cg.register_parented(var, parent)
    cg.add(var.set_initial_value(config[CONF_INITIAL_VALUE]))
