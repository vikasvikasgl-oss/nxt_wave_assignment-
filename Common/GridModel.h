#ifndef ARTICULUS_GRID_MODEL_H
#define ARTICULUS_GRID_MODEL_H

#include "Config.h"
#include "GeometryTypes.h"
#include <vector>

//! Stores the binary selection state of every point in the 20x20 grid.
class GridModel
{
public:
    //! Construct a grid model with all points unselected.
    GridModel();

    //! Reset all 400 grid points to unselected.
    void clear();

    //! Check whether grid point (col, row) is valid.
    //! \param col  Column index.
    //! \param row  Row index.
    //! \return     True if both indices lie in [0, 19].
    static bool isValidIndex(int col, int row);

    //! Return whether grid point (col, row) is currently selected.
    //! \param col  Column index (0..19).
    //! \param row  Row index (0..19).
    //! \return     True if selected; false if unselected or out of range.
    bool isSelected(int col, int row) const;

    //! Explicitly set the selection state of grid point (col, row).
    //! \param col      Column index (0..19).
    //! \param row      Row index (0..19).
    //! \param selected New selection state.
    void setSelected(int col, int row, bool selected);

    //! Toggle the selection state of grid point (col, row).
    //! \param col  Column index (0..19).
    //! \param row  Row index (0..19).
    //! \return     New selection state after toggling (false if out of range).
    bool toggle(int col, int row);

    //! Replace the selection using a list of grid points (existing selection is cleared first).
    //! \param points   Grid points to mark as selected.
    void setSelectedPoints(const std::vector<GridPoint>& points);

    //! Collect all currently selected discrete grid coordinates.
    //! \return Selected points in deterministic row-major order.
    std::vector<GridPoint> selectedGridPoints() const;

    //! Collect all currently selected points as floating-point coordinates in grid space.
    //! \return Selected points in deterministic row-major order.
    std::vector<Point2D> selectedPoints() const;

    //! Return the count of currently selected points.
    int selectedCount() const;

private:
    bool _selected[ArticulusConfig::GRID_SIZE][ArticulusConfig::GRID_SIZE];
};

#endif // ARTICULUS_GRID_MODEL_H
