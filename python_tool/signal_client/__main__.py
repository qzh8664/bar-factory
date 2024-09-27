import argparse
import datetime
import sys
from .app import CtaApp


def main():
    app = CtaApp()
    try:
        app.run()
    except KeyboardInterrupt:
        pass
    finally:
        app.shutdown()


if __name__ == '__main__':
    main()
