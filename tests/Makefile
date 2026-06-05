all:
	python -m venv env
	env/bin/pip install -r requirements
	env/bin/pytest

clean:
	rm -rf env
	rm -rf __pycache__
	rm -f out.log
	rm -f httpd
