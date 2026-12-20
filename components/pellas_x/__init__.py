"""Composant natif ESPHome pour le brûleur à granulés Pellas X (bus RS485 Plum ecoNET).

Écoute passive : le composant ne transmet rien sur le bus.
"""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.components import binary_sensor, sensor, text_sensor, uart
from esphome.const import (
    CONF_ID,
    CONF_TRIGGER_ID,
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
    UNIT_PERCENT,
    UNIT_SECOND,
)

CODEOWNERS = ["@didou"]
DEPENDENCIES = ["uart"]
AUTO_LOAD = ["sensor", "binary_sensor", "text_sensor"]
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

CONF_TEMP_EAU = "temp_eau"
CONF_TEMP_CT4 = "temp_ct4"
CONF_PUISSANCE = "puissance"
CONF_VENTILATEUR = "ventilateur"
CONF_TRAMES = "trames"
CONF_VIS1_RUNTIME = "vis1_runtime"
CONF_VIS1 = "vis1"
CONF_VIS2 = "vis2"
CONF_BOUGIE = "bougie"
CONF_VENTILATEUR_MARCHE = "ventilateur_marche"
CONF_PHASE = "phase"
CONF_SORTIES = "sorties"
CONF_SORTIES_44 = "sorties_44"
CONF_ETAT = "etat"

CONF_DEBUG_OCTETS = "debug_octets"
CONF_DEBUG_PHASE = "debug_phase"
CONF_SEUIL_FLAMME = "seuil_flamme"
CONF_PUBLISH_INTERVAL = "publish_interval"
CONF_ON_PARAMETER_CHANGE = "on_parameter_change"
CONF_ON_SCREEN_WRITE = "on_screen_write"

ICON_SCREW = "mdi:screw-lag"
ICON_FIRE = "mdi:fire"
CONF_FLAMME = "flamme"

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(PellasX),
            cv.Optional(CONF_DEBUG_OCTETS, default=False): cv.boolean,
            cv.Optional(CONF_DEBUG_PHASE, default=False): cv.boolean,
            cv.Optional(CONF_SEUIL_FLAMME, default=30.0): cv.percentage_int,
            cv.Optional(CONF_PUBLISH_INTERVAL, default="5s"): cv.positive_time_period_milliseconds,
            cv.Optional(CONF_TEMP_EAU): sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                accuracy_decimals=1,
                device_class=DEVICE_CLASS_TEMPERATURE,
                state_class=STATE_CLASS_MEASUREMENT,
                icon="mdi:water-thermometer",
            ),
            cv.Optional(CONF_TEMP_CT4): sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                accuracy_decimals=1,
                device_class=DEVICE_CLASS_TEMPERATURE,
                state_class=STATE_CLASS_MEASUREMENT,
                icon=ICON_THERMOMETER,
            ),
            cv.Optional(CONF_FLAMME): sensor.sensor_schema(
                unit_of_measurement=UNIT_PERCENT,
                accuracy_decimals=0,
                state_class=STATE_CLASS_MEASUREMENT,
                icon=ICON_FIRE,
            ),
            cv.Optional(CONF_PUISSANCE): sensor.sensor_schema(
                unit_of_measurement=UNIT_KILOWATT,
                accuracy_decimals=1,
                device_class=DEVICE_CLASS_POWER,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
            cv.Optional(CONF_VENTILATEUR): sensor.sensor_schema(
                unit_of_measurement=UNIT_PERCENT,
                accuracy_decimals=0,
                state_class=STATE_CLASS_MEASUREMENT,
                icon=ICON_FAN,
            ),
            cv.Optional(CONF_TRAMES): sensor.sensor_schema(
                accuracy_decimals=0,
                state_class=STATE_CLASS_TOTAL_INCREASING,
                icon=ICON_COUNTER,
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            cv.Optional(CONF_VIS1_RUNTIME): sensor.sensor_schema(
                unit_of_measurement=UNIT_SECOND,
                accuracy_decimals=0,
                state_class=STATE_CLASS_TOTAL_INCREASING,
                icon=ICON_SCREW,
            ),
            cv.Optional(CONF_VIS1): binary_sensor.binary_sensor_schema(icon=ICON_SCREW),
            cv.Optional(CONF_VIS2): binary_sensor.binary_sensor_schema(icon=ICON_SCREW),
            cv.Optional(CONF_BOUGIE): binary_sensor.binary_sensor_schema(icon="mdi:fire-circle"),
            cv.Optional(CONF_VENTILATEUR_MARCHE): binary_sensor.binary_sensor_schema(icon=ICON_FAN),
            cv.Optional(CONF_PHASE): text_sensor.text_sensor_schema(icon="mdi:progress-clock"),
            cv.Optional(CONF_SORTIES): text_sensor.text_sensor_schema(
                icon="mdi:electric-switch", entity_category=ENTITY_CATEGORY_DIAGNOSTIC
            ),
            cv.Optional(CONF_SORTIES_44): text_sensor.text_sensor_schema(
                icon="mdi:electric-switch", entity_category=ENTITY_CATEGORY_DIAGNOSTIC
            ),
            cv.Optional(CONF_ETAT): text_sensor.text_sensor_schema(icon=ICON_FIRE),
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

SENSORS = {
    CONF_TEMP_EAU: "set_temp_eau",
    CONF_TEMP_CT4: "set_temp_ct4",
    CONF_FLAMME: "set_flamme",
    CONF_PUISSANCE: "set_puissance",
    CONF_VENTILATEUR: "set_ventilateur",
    CONF_TRAMES: "set_trames",
    CONF_VIS1_RUNTIME: "set_vis1_runtime",
}
BINARY_SENSORS = {
    CONF_VIS1: "set_vis1",
    CONF_VIS2: "set_vis2",
    CONF_BOUGIE: "set_bougie",
    CONF_VENTILATEUR_MARCHE: "set_ventilateur_marche",
}
TEXT_SENSORS = {
    CONF_PHASE: "set_phase",
    CONF_SORTIES: "set_sorties",
    CONF_SORTIES_44: "set_sorties_44",
    CONF_ETAT: "set_etat",
}


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    cg.add(var.set_debug_octets(config[CONF_DEBUG_OCTETS]))
    cg.add(var.set_debug_phase(config[CONF_DEBUG_PHASE]))
    cg.add(var.set_seuil_flamme(config[CONF_SEUIL_FLAMME]))
    cg.add(var.set_publish_interval(config[CONF_PUBLISH_INTERVAL]))

    for key, setter in SENSORS.items():
        if key in config:
            sens = await sensor.new_sensor(config[key])
            cg.add(getattr(var, setter)(sens))
    for key, setter in BINARY_SENSORS.items():
        if key in config:
            bs = await binary_sensor.new_binary_sensor(config[key])
            cg.add(getattr(var, setter)(bs))
    for key, setter in TEXT_SENSORS.items():
        if key in config:
            ts = await text_sensor.new_text_sensor(config[key])
            cg.add(getattr(var, setter)(ts))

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


RESET_ACTION_SCHEMA = automation.maybe_simple_id(
    {cv.GenerateID(CONF_ID): cv.use_id(PellasX)}
)


@automation.register_action(
    "pellas_x.reset_vis1_runtime", ResetRuntimeAction, RESET_ACTION_SCHEMA, synchronous=True
)
async def reset_runtime_to_code(config, action_id, template_arg, args):
    parent = await cg.get_variable(config[CONF_ID])
    return cg.new_Pvariable(action_id, template_arg, parent)
