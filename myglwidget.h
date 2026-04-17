#ifndef MYGLWIDGET_H
#define MYGLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QKeyEvent>
#include <QMatrix4x4>
#include <vector>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

struct MeshData
{
    std::vector<float> vertices;

    GLuint VAO = 0;
    GLuint VBO = 0;

    int vertexCount = 0;
    bool ready = false;
};

class MyGLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT

public:
    explicit MyGLWidget(QWidget *parent = nullptr);
    ~MyGLWidget();

    bool loadModelParts(const QString &platformPath,
                        const QString &barrelPath);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    bool loadSingleMesh(const QString &path, MeshData &mesh, float &scaleOut);
    void setupMesh(MeshData &mesh);
    void drawMesh(const MeshData &mesh,
                  const QMatrix4x4 &model,
                  const QMatrix4x4 &view,
                  const QMatrix4x4 &projection);

private:
    QOpenGLShaderProgram program;

    MeshData platformMesh;
    MeshData barrelMesh;

    bool modelLoaded = false;

    float globalScale = 1.0f;

    float platformYaw = 0.0f;
    float barrelPitch = 0.0f;

    QVector3D barrelPivot = QVector3D(0.0f, 0.35f, 0.75f);
};

#endif
