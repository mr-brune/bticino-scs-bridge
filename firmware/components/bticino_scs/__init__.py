import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import automation
from esphome.components import remote_base

AUTO_LOAD = ["remote_base"]
CONFIG_SCHEMA = cv.Schema({})

remote_base_ns = cg.esphome_ns.namespace("remote_base")
BTicinoSCSData = remote_base_ns.class_("BTicinoSCSData")
BTicinoSCSProtocol = remote_base_ns.class_("BTicinoSCSProtocol")
BTicinoSCSTransmitAction = remote_base_ns.class_(
    "BTicinoSCSTransmitAction", automation.Action
)
BTicinoSCSTrigger = remote_base_ns.class_(
    "BTicinoSCSTrigger", remote_base.RemoteReceiverTrigger
)
BTicinoSCSDumper = remote_base_ns.class_(
    "BTicinoSCSDumper", remote_base.RemoteReceiverDumperBase
)
BTicinoSCSBinarySensor = remote_base_ns.class_(
    "BTicinoSCSBinarySensor", remote_base.RemoteReceiverBinarySensorBase
)

CONF_RAW = "raw"
CONF_BYTES = "bytes"
CONF_TRANSMITTER_ID = "transmitter_id"

CONF_SWITCH = "switch"
CONF_SHUTTER = "shutter"
CONF_DIMMER = "dimmer"
CONF_UNLOCK = "unlock"
CONF_A = "a"
CONF_PL = "pl"
CONF_STATE = "state"
CONF_ACTION = "action"
CONF_LEVEL = "level"

SHUTTER_ACTIONS = {
    "open": 0x08,
    "up": 0x08,
    "alza": 0x08,
    "close": 0x09,
    "down": 0x09,
    "abbassa": 0x09,
    "stop": 0x0A,
}

BTICINO_SCS_TRANSMIT_SCHEMA = cv.Any(
    cv.Schema(
        {
            cv.GenerateID(CONF_TRANSMITTER_ID): cv.use_id(
                remote_base.RemoteTransmitterBase
            ),
            cv.Required(CONF_RAW): cv.ensure_list(cv.hex_uint8_t),
        }
    ),
    cv.Schema(
        {
            cv.GenerateID(CONF_TRANSMITTER_ID): cv.use_id(
                remote_base.RemoteTransmitterBase
            ),
            cv.Required(CONF_BYTES): cv.ensure_list(cv.hex_uint8_t),
        }
    ),
    # Comando rapido Interruttore Luce
    cv.Schema(
        {
            cv.GenerateID(CONF_TRANSMITTER_ID): cv.use_id(
                remote_base.RemoteTransmitterBase
            ),
            cv.Required(CONF_SWITCH): cv.Schema(
                {
                    cv.Required(CONF_A): cv.int_range(min=0, max=15),
                    cv.Required(CONF_PL): cv.int_range(min=0, max=15),
                    cv.Required(CONF_STATE): cv.boolean,
                }
            ),
        }
    ),
    # Comando rapido Tapparella / Serranda
    cv.Schema(
        {
            cv.GenerateID(CONF_TRANSMITTER_ID): cv.use_id(
                remote_base.RemoteTransmitterBase
            ),
            cv.Required(CONF_SHUTTER): cv.Schema(
                {
                    cv.Required(CONF_A): cv.int_range(min=0, max=15),
                    cv.Required(CONF_PL): cv.int_range(min=0, max=15),
                    cv.Required(CONF_ACTION): cv.one_of(*SHUTTER_ACTIONS, lower=True),
                }
            ),
        }
    ),
    # Comando rapido Dimmer
    cv.Schema(
        {
            cv.GenerateID(CONF_TRANSMITTER_ID): cv.use_id(
                remote_base.RemoteTransmitterBase
            ),
            cv.Required(CONF_DIMMER): cv.Schema(
                {
                    cv.Required(CONF_A): cv.int_range(min=0, max=15),
                    cv.Required(CONF_PL): cv.int_range(min=0, max=15),
                    cv.Required(CONF_LEVEL): cv.int_range(min=0, max=100),
                }
            ),
        }
    ),
    # Comando rapido Sblocco Serratura / Portone
    cv.Schema(
        {
            cv.GenerateID(CONF_TRANSMITTER_ID): cv.use_id(
                remote_base.RemoteTransmitterBase
            ),
            cv.Required(CONF_UNLOCK): cv.Schema(
                {
                    cv.Required(CONF_A): cv.int_range(min=0, max=15),
                }
            ),
        }
    ),
)


@automation.register_action(
    "remote_transmitter.transmit_bticino_scs",
    BTicinoSCSTransmitAction,
    BTICINO_SCS_TRANSMIT_SCHEMA,
    synchronous=True,
)
async def bticino_scs_transmit_to_code(config, action_id, template_arg, args):
    parent = await cg.get_variable(config[CONF_TRANSMITTER_ID])
    var = cg.new_Pvariable(action_id, template_arg)
    cg.add(var.set_transmitter(parent))

    if CONF_RAW in config:
        cg.add(var.set_raw(config[CONF_RAW]))
    elif CONF_BYTES in config:
        cg.add(var.set_bytes(config[CONF_BYTES]))
    elif CONF_SWITCH in config:
        conf = config[CONF_SWITCH]
        cg.add(var.set_switch(conf[CONF_A], conf[CONF_PL], conf[CONF_STATE]))
    elif CONF_SHUTTER in config:
        conf = config[CONF_SHUTTER]
        cmd_byte = SHUTTER_ACTIONS[conf[CONF_ACTION]]
        cg.add(var.set_shutter(conf[CONF_A], conf[CONF_PL], cmd_byte))
    elif CONF_DIMMER in config:
        conf = config[CONF_DIMMER]
        cg.add(var.set_dimmer(conf[CONF_A], conf[CONF_PL], conf[CONF_LEVEL]))
    elif CONF_UNLOCK in config:
        conf = config[CONF_UNLOCK]
        cg.add(var.set_unlock(conf[CONF_A]))
    return var


@remote_base.register_dumper("bticino_scs", BTicinoSCSDumper)
def bticino_scs_dumper(var, config):
    pass


@remote_base.register_trigger("bticino_scs", BTicinoSCSTrigger, BTicinoSCSData)
def bticino_scs_trigger(var, config):
    pass


@remote_base.register_binary_sensor(
    "bticino_scs", BTicinoSCSBinarySensor, cv.Schema({})
)
def bticino_scs_binary_sensor(var, config):
    pass
