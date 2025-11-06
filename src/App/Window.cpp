#include "Window.h"

#include <QMouseEvent>
#include <QLabel>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QVBoxLayout>
#include <QScreen>
#include <QSlider>

#include <array>
#include <iostream>

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#include <tinygltf/tiny_gltf.h>

namespace
{

constexpr std::array<GLfloat, 8> vertices = {
	-1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f, -1.f
};
constexpr std::array<GLuint, 6> indices = {0, 1, 2, 1, 2, 3};

}// namespace

Window::Window() noexcept
{
	const auto formatFPS = [](const auto value) {
		return QString("FPS: %1").arg(QString::number(value));
	};

	auto fps = new QLabel(formatFPS(0), this);
	fps->setStyleSheet("QLabel { color : white; }");

	auto iter_slider = new QSlider();
	iter_slider->setRange(2, 200);
	iter_slider->setValue(cutoff_iterations);
	QObject::connect(iter_slider, &QSlider::valueChanged, [this](int new_val) {this->cutoff_iterations = new_val;});

	auto layout = new QVBoxLayout();
	layout->addWidget(fps, 1);
	layout->addWidget(iter_slider);

	setLayout(layout);

	timer_.start();

	connect(this, &Window::updateUI, [=] {
		fps->setText(formatFPS(ui_.fps));
	});
}

Window::~Window()
{
	{
		// Free resources with context bounded.
		const auto guard = bindContext();
		program_.reset();
	}
}

void Window::onInit()
{
	// Configure shaders
	program_ = std::make_unique<QOpenGLShaderProgram>(this);
	program_->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/Shaders/fractal.vs");
	program_->addShaderFromSourceFile(QOpenGLShader::Fragment,
									  ":/Shaders/fractal.fs");
	program_->link();

	// Create VAO object
	vao_.create();
	vao_.bind();

	// Create VBO
	vbo_.create();
	vbo_.bind();
	vbo_.setUsagePattern(QOpenGLBuffer::StaticDraw);
	vbo_.allocate(vertices.data(), static_cast<int>(vertices.size() * sizeof(GLfloat)));

	// Create IBO
	ibo_.create();
	ibo_.bind();
	ibo_.setUsagePattern(QOpenGLBuffer::StaticDraw);
	ibo_.allocate(indices.data(), static_cast<int>(indices.size() * sizeof(GLuint)));

	// Bind attributes
	program_->bind();

	program_->enableAttributeArray(0);
	program_->setAttributeBuffer(0, GL_FLOAT, 0, 2, 0);

	view_pos_uniform_desc = program_->uniformLocation("view_pos");
	scale_uniform_desc = program_->uniformLocation("scale");
	resolution_uniform_desc = program_->uniformLocation("resolution");
	cutoff_iterations_uniform_desc = program_->uniformLocation("cutoff_iterations");

	// Release all-
	program_->release();

	vao_.release();

	ibo_.release();
	vbo_.release();

	// Clear all FBO buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Window::onRender()
{
	const auto guard = captureMetrics();

	// Clear buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// Bind VAO and shader program
	program_->bind();
	vao_.bind();

	// Update uniform value
	program_->setUniformValue(view_pos_uniform_desc, view_pos);
	program_->setUniformValue(resolution_uniform_desc, resolution);
	program_->setUniformValue(scale_uniform_desc, scale);
	program_->setUniformValue(cutoff_iterations_uniform_desc, cutoff_iterations);

	// Draw
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

	// Release VAO and shader program
	vao_.release();
	program_->release();

	++frameCount_;

	// Request redraw if animated
	if (animated_)
	{
		update();
	}
}

void Window::onResize(const size_t width, const size_t height)
{
	// Configure viewport
	glViewport(0, 0, static_cast<GLint>(width), static_cast<GLint>(height));
	resolution.setX(width);
	resolution.setY(height);
}

void Window::mousePressEvent(QMouseEvent *event) {
	if (!mouse_pressed) {
		mouse_prev_pos = event->pos();
		mouse_pressed = true;
	}
}

void Window::mouseReleaseEvent(QMouseEvent *event) {
	mouse_pressed = false;
};


void Window::mouseMoveEvent(QMouseEvent *event) {
	auto pos = event->pos();
	auto delta = QVector2D{pos - mouse_prev_pos};
	delta.setY(-delta.y());
	delta /= scale / 2;
	view_pos += QVector2D{delta};
	mouse_prev_pos = pos;
}

void Window::keyReleaseEvent(QKeyEvent *event) {
	auto key = event->key();
	if (key == Qt::Key::Key_Down) {
		if (scale > 0.5 + SCALE_STEP) {
			scale -= SCALE_STEP;
		}
	}
	if (key == Qt::Key::Key_Up) {
		scale += SCALE_STEP;
	}
}
void Window::wheelEvent(QWheelEvent *event) {
	constexpr float scroll_coef = 0.5;
	view_pos.setX(view_pos.x() + event->angleDelta().rx() * scroll_coef / scale);
	constexpr float scaling_coef = 0.01;
	scale *= (1 + event->angleDelta().ry() * scaling_coef);
	if (scale < MIN_SCALE) {
		scale = MIN_SCALE;
	}
}

Window::PerfomanceMetricsGuard::PerfomanceMetricsGuard(std::function<void()> callback)
	: callback_{ std::move(callback) }
{
}

Window::PerfomanceMetricsGuard::~PerfomanceMetricsGuard()
{
	if (callback_)
	{
		callback_();
	}
}

auto Window::captureMetrics() -> PerfomanceMetricsGuard
{
	return PerfomanceMetricsGuard{
		[&] {
			if (timer_.elapsed() >= 1000)
			{
				const auto elapsedSeconds = static_cast<float>(timer_.restart()) / 1000.0f;
				ui_.fps = static_cast<size_t>(std::round(frameCount_ / elapsedSeconds));
				frameCount_ = 0;
				emit updateUI();
			}
		}
	};
}
