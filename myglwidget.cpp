#include "myglwidget.h"
#include <QDebug>

MyGLWidget::MyGLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
}

MyGLWidget::~MyGLWidget() {}

bool MyGLWidget::loadModelParts(const QString &platformPath,
                                const QString &barrelPath)
{
    float s1, s2;

    qDebug() << "Platform yükleniyor...";
    if (!loadSingleMesh(platformPath, platformMesh, s1))
        return false;

    qDebug() << "Barrel yükleniyor...";
    if (!loadSingleMesh(barrelPath, barrelMesh, s2))
        return false;

    globalScale = std::min(s1, s2);

    modelLoaded = true;

    update(); // initializeGL sonrası setup yapılacak

    return true;
}

bool MyGLWidget::loadSingleMesh(const QString &path, MeshData &mesh, float &scaleOut)
{
    Assimp::Importer importer;

    const aiScene* scene = importer.ReadFile(
        path.toStdString(),
        aiProcess_Triangulate |
            aiProcess_GenNormals |
            aiProcess_JoinIdenticalVertices
        );

    if (!scene || !scene->HasMeshes()) {
        qDebug() << "Model yüklenemedi:" << importer.GetErrorString();
        return false;
    }

    mesh.vertices.clear();

    float minX=1e9, minY=1e9, minZ=1e9;
    float maxX=-1e9, maxY=-1e9, maxZ=-1e9;

    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        aiMesh* m = scene->mMeshes[0];

        for (unsigned int f = 0; f < m->mNumFaces; ++f)
        {
            aiFace face = m->mFaces[f];

            for (unsigned int j = 0; j < face.mNumIndices; ++j)
            {
                int idx = face.mIndices[j];
                aiVector3D v = m->mVertices[idx];

                mesh.vertices.push_back(v.x);
                mesh.vertices.push_back(v.y);
                mesh.vertices.push_back(v.z);
            }
        }
    }

    float maxDim = std::max({maxX-minX, maxY-minY, maxZ-minZ});
    scaleOut = (maxDim > 0.0001f) ? 1.0f / maxDim : 1.0f;

    mesh.vertexCount = mesh.vertices.size() / 3;
    float centerX = (minX + maxX) / 2.0f;
    float centerY = (minY + maxY) / 2.0f;
    float centerZ = (minZ + maxZ) / 2.0f;

    for (size_t i = 0; i < mesh.vertices.size(); i += 3)
    {
        mesh.vertices[i]   -= centerX;
        mesh.vertices[i+1] -= centerY;
        mesh.vertices[i+2] -= centerZ;
    }

    return true;
}

void MyGLWidget::setupMesh(MeshData &mesh)
{
    if (mesh.ready) return;

    glGenVertexArrays(1, &mesh.VAO);
    glGenBuffers(1, &mesh.VBO);

    glBindVertexArray(mesh.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);

    glBufferData(GL_ARRAY_BUFFER,
                 mesh.vertices.size() * sizeof(float),
                 mesh.vertices.data(),
                 GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3*sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    mesh.ready = true;
}

void MyGLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);

    program.addShaderFromSourceCode(QOpenGLShader::Vertex,
                                    "#version 330 core\n"
                                    "layout (location = 0) in vec3 position;\n"
                                    "uniform mat4 MVP;\n"
                                    "void main(){ gl_Position = MVP * vec4(position,1.0); }");

    program.addShaderFromSourceCode(QOpenGLShader::Fragment,
                                    "#version 330 core\n"
                                    "out vec4 FragColor;\n"
                                    "void main(){ FragColor = vec4(0.7,0.72,0.75,1.0); }");

    program.link();
}

void MyGLWidget::resizeGL(int w, int h)
{
    glViewport(0,0,w,h);
}

void MyGLWidget::drawMesh(const MeshData &mesh,
                          const QMatrix4x4 &model,
                          const QMatrix4x4 &view,
                          const QMatrix4x4 &projection)
{
    if (!mesh.ready) return;

    QMatrix4x4 mvp = projection * view * model;
    program.setUniformValue("MVP", mvp);

    glBindVertexArray(mesh.VAO);
    glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
}

void MyGLWidget::paintGL()
{
    glClearColor(0.08f,0.10f,0.14f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!modelLoaded) return;

    // 🔥 GPU yükleme burada (safe)
    setupMesh(platformMesh);
    setupMesh(barrelMesh);

    QMatrix4x4 view;
    view.translate(0,-0.5f,-15);

    QMatrix4x4 proj;
    proj.perspective(45.0f, float(width())/height(), 0.1f, 100);

    program.bind();

    // PLATFORM
    QMatrix4x4 platformModel;
    platformModel.scale(globalScale);
    platformModel.rotate(platformYaw,0,1,0);

    drawMesh(platformMesh, platformModel, view, proj);

    // NAMLU
    QMatrix4x4 barrelModel = platformModel;

    barrelModel.translate(barrelPivot);
    barrelModel.rotate(barrelPitch,1,0,0);
    barrelModel.translate(-barrelPivot);

    drawMesh(barrelMesh, barrelModel, view, proj);

    program.release();
}

void MyGLWidget::keyPressEvent(QKeyEvent *event)
{
    switch(event->key())
    {
    case Qt::Key_Left:  platformYaw -= 2; break;
    case Qt::Key_Right: platformYaw += 2; break;

    case Qt::Key_Up:
        barrelPitch += 2;
        if (barrelPitch > 45) barrelPitch = 45;
        break;

    case Qt::Key_Down:
        barrelPitch -= 2;
        if (barrelPitch < -45) barrelPitch = -45;
        break;
    }

    update();
}
