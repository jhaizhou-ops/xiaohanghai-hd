"""海图上一共几处，照 sites.h"""
import re
from pathlib import Path
SITES=int(re.search(r'#define CHART_SITES (\d+)',(Path(__file__).with_name('sites.h')).read_text())[1])
