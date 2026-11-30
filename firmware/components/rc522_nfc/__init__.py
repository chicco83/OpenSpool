# rc522_nfc — v1.00 — 2026-11-30
# Lettore RC522 (MFRC522) via SPI che produce gli stessi eventi on_tag / on_tag_removed
# del componente pn532 (stesso tipo nfc::NfcTag), cosi' i file conf.d restano quasi uguali.
# Legge: tag Bambu Lab (MiFare Classic, chiavi derivate dall'UID) e tag NTAG/Ultralight
# con NDEF (tag OpenSpool). NON scrive tag.
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation, pins
from esphome.components import nfc, spi
from esphome.const import (
    CONF_ID,
    CONF_ON_TAG,
    CONF_ON_TAG_REMOVED,
    CONF_RESET_PIN,
    CONF_TRIGGER_ID,
)

DEPENDENCIES = ["spi"]
AUTO_LOAD = ["nfc"]
MULTI_CONF = True

rc522_nfc_ns = cg.esphome_ns.namespace("rc522_nfc")
RC522Nfc = rc522_nfc_ns.class_("RC522Nfc", cg.PollingComponent, spi.SPIDevice)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(RC522Nfc),
            cv.Optional(CONF_RESET_PIN): pins.gpio_output_pin_schema,
            cv.Optional(CONF_ON_TAG): automation.validate_automation(
                {cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(nfc.NfcOnTagTrigger)}
            ),
            cv.Optional(CONF_ON_TAG_REMOVED): automation.validate_automation(
                {cv.GenerateID(CONF_TRIGGER_ID): cv.declare_id(nfc.NfcOnTagTrigger)}
            ),
        }
    )
    .extend(cv.polling_component_schema("500ms"))
    .extend(spi.spi_device_schema(cs_pin_required=True, default_data_rate="1MHz"))
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await spi.register_spi_device(var, config)

    if CONF_RESET_PIN in config:
        reset = await cg.gpio_pin_expression(config[CONF_RESET_PIN])
        cg.add(var.set_reset_pin(reset))

    for conf in config.get(CONF_ON_TAG, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID])
        cg.add(var.register_ontag_trigger(trigger))
        await automation.build_automation(
            trigger, [(cg.std_string, "x"), (nfc.NfcTag, "tag")], conf
        )

    for conf in config.get(CONF_ON_TAG_REMOVED, []):
        trigger = cg.new_Pvariable(conf[CONF_TRIGGER_ID])
        cg.add(var.register_ontagremoved_trigger(trigger))
        await automation.build_automation(
            trigger, [(cg.std_string, "x"), (nfc.NfcTag, "tag")], conf
        )
