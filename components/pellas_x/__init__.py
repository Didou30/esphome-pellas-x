"""Composant natif ESPHome pour le brûleur à granulés Pellas X (bus RS485 Plum ecoNET).

Écoute seule : le composant ne transmet rien sur le bus.
Les entités sont déclarées par les plateformes sensor, binary_sensor,
text_sensor, button et number de ce composant.
"""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.components import uart
from esphome.const import CONF_ID, CONF_TRIGGER_ID

CODEOWNERS = ["@Didou30"]
DEPENDENCIES = ["uart"]
MULTI_CONF = True

pellas_x_ns = cg.esphome_ns.namespace("pellas_x")
PellasX = pellas_x_ns.class_("PellasX", cg.Component, uart.UARTDevice)

ParameterChangeTrigger = pellas_x_ns.class_(
    "ParameterChangeTrigger", automation.Trigger.template(cg.uint8, cg.uint8, cg.uint8)
)
ScreenWriteTrigger = pellas_x_ns.class_(
    "ScreenWriteTrigger", automation.Trigger.template(cg.uint8, cg.uint8)
)
ResetRuntimeAction = pellas_x_ns.class_("ResetRuntimeAction", automation.Action)

CONF_PELLAS_X_ID = "pellas_x_id"
CONF_SEUIL_FLAMME = "seuil_flamme"
CONF_PCI = "pci"
CONF_PUBLISH_INTERVAL = "publish_interval"
CONF_DEBUG_OCTETS = "debug_octets"
CONF_DEBUG_PHASE = "debug_phase"
CONF_ON_PARAMETER_CHANGE = "on_parameter_change"
CONF_ON_SCREEN_WRITE = "on_screen_write"

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(PellasX),
            cv.Optional(CONF_SEUIL_FLAMME, default=30.0): cv.percentage_int,
            cv.Optional(CONF_PCI, default=4.8): cv.positive_float,
            cv.Optional(CONF_PUBLISH_INTERVAL, default="5s"): cv.positive_time_period_milliseconds,
            cv.Optional(CONF_DEBUG_OCTETS, default=False): cv.boolean,
            cv.Optional(CONF_DEBUG_PHASE, default=False): cv.boolean,
            cv.Optional(CONF_ON_PARAMETER_CHANGE): automation.validate_automation(
                {cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(ParameterChangeTrigger)}
            ),
            cv.Optional(CONF_ON_SCREEN_WRITE): automation.validate_automation(
                {cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(ScreenWriteTrigger)}
            ),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
)

# Schéma commun aux plateformes filles
PELLAS_X_CHILD_SCHEMA = cv.Schema(
    {cv.GenerateID(CONF_PELLAS_X_ID): cv.use_id(PellasX)}
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    cg.add(var.set_seuil_flamme(config[CONF_SEUIL_FLAMME]))
    cg.add(var.set_pci(config[CONF_PCI]))
    cg.add(var.set_publish_interval(config[CONF_PUBLISH_INTERVAL]))
    cg.add(var.set_debug_octets(config[CONF_DEBUG_OCTETS]))
    cg.add(var.set_debug_phase(config[CONF_DEBUG_PHASE]))

    for conf in config.get(CONF_ON_PARAMETER_CHANGE, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(
            trigger,
            [(cg.uint8, "index"), (cg.uint8, "ancienne"), (cg.uint8, "nouvelle")],
            conf,
        )
    for conf in config.get(CONF_ON_SCREEN_WRITE, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID], var)
        await automation.build_automation(
            trigger, [(cg.uint8, "index"), (cg.uint8, "valeur")], conf
        )


@automation.register_action(
    "pellas_x.reset_vis1_runtime",
    ResetRuntimeAction,
    automation.maybe_simple_id({cv.GenerateID(): cv.use_id(PellasX)}),
    synchronous=True,
)
async def reset_runtime_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    return var
