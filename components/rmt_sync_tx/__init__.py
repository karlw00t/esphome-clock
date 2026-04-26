import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID
from esphome import pins
from esphome.core import CORE
from esphome.components import esp32
import os

import logging

_LOGGER = logging.getLogger(__name__)

CODEOWNERS = ["josh"]
DEPENDENCIES = ["esp32"]

rmt_sync_tx_ns = cg.esphome_ns.namespace("rmt_sync_tx")
RmtSyncTx = rmt_sync_tx_ns.class_("RmtSyncTx", cg.Component)

cg.add_build_flag("-DUSING_ESP_IDF")

CONF_CLOCK_PIN = "clock_pin"
CONF_DATA_PIN = "data_pin"

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(RmtSyncTx),
    cv.Required(CONF_CLOCK_PIN): pins.internal_gpio_output_pin_number,
    cv.Required(CONF_DATA_PIN): pins.internal_gpio_output_pin_number,
}).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    _LOGGER.info("Successfully started rmt_sync_tx code generation")

    _LOGGER.info("Searching for rmt_tx.h in the build environment...")

    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_clock_pin(config[CONF_CLOCK_PIN]))
    cg.add(var.set_data_pin(config[CONF_DATA_PIN]))

    # We point to the 'include' folder so that #include "driver/rmt_tx.h" works
    cg.add_build_flag("-I/data/cache/platformio/packages/framework-espidf/components/esp_driver_rmt/include")
    
    # We also need the base RMT types (often in the 'interface' or 'include' dir)
    cg.add_build_flag("-I/data/cache/platformio/packages/framework-espidf/components/esp_driver_rmt/include/driver")

    esp32.add_idf_component(**{
        "name": "esp_driver_rmt",
        "path": "/data/cache/platformio/packages/framework-espidf/components/esp_driver_rmt"
    })