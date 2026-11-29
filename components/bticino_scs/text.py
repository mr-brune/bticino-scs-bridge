import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import remote_base, text
from esphome.const import CONF_MAX_LENGTH, CONF_MIN_LENGTH

CONF_TRANSMITTER_ID = "transmitter_id"

bticino_scs_ns = cg.esphome_ns.namespace("bticino_scs")
BTicinoSCSText = bticino_scs_ns.class_(
    "BTicinoSCSText", text.Text, cg.Component
)


def validate(config):
    if config[CONF_MIN_LENGTH] > config[CONF_MAX_LENGTH]:
        raise cv.Invalid("min_length must be less than or equal to max_length")
    return config


CONFIG_SCHEMA = cv.All(
    text.text_schema(BTicinoSCSText)
    .extend(
        {
            cv.GenerateID(CONF_TRANSMITTER_ID): cv.use_id(
                remote_base.RemoteTransmitterBase
            ),
            cv.Optional(CONF_MIN_LENGTH, default=20): cv.uint8_t,
            cv.Optional(CONF_MAX_LENGTH, default=47): cv.uint8_t,
        }
    ),
    validate,
)


async def to_code(config):
    var = await text.new_text(
        config,
        min_length=config[CONF_MIN_LENGTH],
        max_length=config[CONF_MAX_LENGTH],
    )
    await cg.register_component(var, config)
    transmitter = await cg.get_variable(config[CONF_TRANSMITTER_ID])
    cg.add(var.set_transmitter(transmitter))
