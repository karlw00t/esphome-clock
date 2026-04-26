import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID
from esphome import pins
from esphome.components import time as time_
from esphome.components import esp32

import logging

_LOGGER = logging.getLogger(__name__)

CODEOWNERS = ["josh"]
DEPENDENCIES = ["esp32"]

CONF_CLOCK_PIN = "clock_pin"
CONF_DATA_PIN = "data_pin"
CONF_BLANK_FRAMES = "blank_frames"
CONF_TIME_ID = "time_id"

leafre_clock_ns = cg.esphome_ns.namespace("leafre_clock")
LeafreClock = leafre_clock_ns.class_("LeafreClock", cg.Component)

cg.add_build_flag("-DUSING_ESP_IDF")

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(LeafreClock),
    cv.Required(CONF_CLOCK_PIN): pins.internal_gpio_output_pin_number,
    cv.Required(CONF_DATA_PIN): pins.internal_gpio_output_pin_number,
    cv.Optional(CONF_BLANK_FRAMES, default=5): cv.int_range(min=0, max=50),
    cv.Required(CONF_TIME_ID): cv.use_id(time_.RealTimeClock),
}).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    _LOGGER.info("Starting leafre_clock code generation")

    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_clock_pin(config[CONF_CLOCK_PIN]))
    cg.add(var.set_data_pin(config[CONF_DATA_PIN]))
    cg.add(var.set_blank_frames(config[CONF_BLANK_FRAMES]))
    time_component = await cg.get_variable(config[CONF_TIME_ID])
    cg.add(var.set_time_source(time_component))


    #TODO:
    # update to this?
    # esp32.add_idf_component(**{
    # "name": "esp_driver_rmt",
    # })
    cg.add_build_flag("-I/data/cache/platformio/packages/framework-espidf/components/esp_driver_rmt/include")
    cg.add_build_flag("-I/data/cache/platformio/packages/framework-espidf/components/esp_driver_rmt/include/driver")

    esp32.add_idf_component(**{
        "name": "esp_driver_rmt",
        "path": "/data/cache/platformio/packages/framework-espidf/components/esp_driver_rmt"
    })
