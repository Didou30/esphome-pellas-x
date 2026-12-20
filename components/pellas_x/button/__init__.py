import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import button
from esphome.const import ENTITY_CATEGORY_CONFIG

from .. import CONF_PELLAS_X_ID, PELLAS_X_CHILD_SCHEMA, pellas_x_ns

DEPENDENCIES = ["pellas_x"]

PellasXResetButton = pellas_x_ns.class_("PellasXResetButton", button.Button)

CONFIG_SCHEMA = button.button_schema(
    PellasXResetButton,
    icon="mdi:restart",
    entity_category=ENTITY_CATEGORY_CONFIG,
).extend(PELLAS_X_CHILD_SCHEMA)


async def to_code(config):
    var = await button.new_button(config)
    parent = await cg.get_variable(config[CONF_PELLAS_X_ID])
    await cg.register_parented(var, parent)
