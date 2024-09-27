import uuid
import logging
from threading import Thread
from http import HTTPStatus
from xmlrpc.server import SimpleXMLRPCServer
from xmlrpc.server import SimpleXMLRPCRequestHandler


class RequestHandler(SimpleXMLRPCRequestHandler):

    rpc_paths = ('/RPC2',)

    logger = logging.getLogger('cta.rpc')

    def log_request(self, code='-', size='-'):
        if isinstance(code, HTTPStatus):
            code = code.value
        self.logger.info('"%s" %s %s',
                         self.requestline, str(code), str(size))

class RpcServer(Thread):

    def __init__(self, handler, port, debug=False):
        self.handler = handler
        self.port = port
        self.server = SimpleXMLRPCServer(
            ('localhost', port),
            requestHandler=RequestHandler,
            allow_none=True)
        self.server.register_introspection_functions()
        self.server.register_function(self.do, name='do')
        self.logger = logging.getLogger('cta.rpc')
        self.debug = debug

        super().__init__()

    def do(self, cmd, kwargs):
        '''
        JUST WRAPPER FOR LOGGING
        '''
        rid = uuid.uuid4()
        self.logger.info("request: (id){} (cmd){} (args){}".format(rid, cmd, kwargs))
        try:
            result = self.handler(cmd, kwargs)
        except Exception as exc:
            if self.debug:
                self.logger.error("request: (id){} (reason){}".format(rid, exc), exc_info=exc)
            else:
                self.logger.error("request: (id){} (reason){}".format(rid, exc))
            return {
                'ok': False,
                'reason': str(exc)
            }
        else:
            self.logger.info("request: (id){} success".format(rid))
            return {
                'ok': True,
                'result': result
            }

    def run(self):
        self.logger.info("listen on localhost:{}".format(self.port))
        self.server.serve_forever()

    def stop(self):
        self.server.shutdown()
        self.server.server_close()
        self.join()
