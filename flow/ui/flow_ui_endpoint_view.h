#pragma once
#include "flow_database.h"
#include "flow_endpoint.h"
#include "etc_qt_widgets.h"

namespace flow
{
class ActivityIndicator : public QWidget
{
  Q_OBJECT

public:
  ActivityIndicator(QWidget* parent = nullptr);

  void Start();
  void Stop();
  QSize sizeHint() const override;

protected:
  void paintEvent(QPaintEvent* event) override;

private:
  QTimer* update_ = nullptr;
  QElapsedTimer timer_;
};

class EndpointView : public QWidget, public DatabaseCallbacks
{
  Q_OBJECT

public:
  EndpointView(QWidget* parent = nullptr);
  ~EndpointView() override;

protected:
  void showEvent(QShowEvent* event) override;

private:
  struct Row
  {
    ActivityIndicator* activity = nullptr;
    QLabel* type = nullptr;
    QLabel* desc = nullptr;
    QLabel* state = nullptr;
    std::optional<QAbstractSocket::SocketState> state_value;
  };

  typedef std::vector<Row> RowList;

  QGridLayout* grid_ = nullptr;
  RowList rows_;
  ObjectDirtyFlags dirty_;

  void AddEndpoints(const QString& type, const EndpointList& endpoints, size_t& index);
  void Refresh();
  void RefreshEndpoints(bool has_state, const EndpointStatusList& endpoints, size_t& index);
  void RefreshSettings();
  void RefreshEngine();
  void DatabaseCallback_Changed(const ObjectKeyList& keys) override;
};
}  // namespace flow
